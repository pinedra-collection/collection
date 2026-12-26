// Reuse iMUSE's SPSC queue, mixer, sample hold and SB16 coefficients.
// The stock renderer rounds a 48000 / 22050 ratio down to two.
#define ImWaveRenderer_Init reference_init
#define ImWaveRenderer_PullSamples reference_pull
#include <wave_renderer.c>
#undef ImWaveRenderer_Init
#undef ImWaveRenderer_PullSamples

#include <arm_neon.h>

enum { PHASES = 320, STEP = 147, HISTORY = 64, BLOCK = 256, INPUT = 120 };
_Static_assert(IM_WAVERENDERER_FIR_TAPS == 2*HISTORY-1, "SB16 filter length changed");
_Static_assert((BLOCK*STEP + PHASES-1)/PHASES <= INPUT, "input scratch too small");

int ImWaveRenderer_Init(imuse_t *im)
{
    ImuseConfig *cfg = &im->commands.config;
    if (cfg->outputSampleRate != 48000 || !cfg->waveSpeed) return reference_init(im);
    // Only the wave filter design uses the original 2x reference rate.
    // The MIDI backend has already opened at 48 kHz.
    cfg->outputSampleRate = 44100;
    int result = reference_init(im);
    cfg->outputSampleRate = im->wave_renderer.outputSampleRate = 48000;
    return result;
}

// The original SB16 filter runs on two copies of each 22.05 kHz sample.
// The half-band coefficients at odd taps are zero except for the center
// tap (63). Thus each pair of outputs shares the entire side-tap sum.
// Compute eight stereo sums at once. The last vector uses zero padding.
static void side_taps(const ImWaveRendererState *r, const float *x, float *sums, int n)
{
    for (int i = 0; i < n; i += 8) {
        float32x4_t a = vdupq_n_f32(0), b = a, c = a, d = a;
        for (int k = 0; k < r->firPairCount; ++k) {
            int tap = r->firPairTaps[k] / 2;
            const float *old = x + 2*(i + tap);
            const float *recent = x + 2*(i + HISTORY-1 - tap);
            float w = r->firPairCoefficients[k];
            a = vmlaq_n_f32(a, vaddq_f32(vld1q_f32(old), vld1q_f32(recent)), w);
            b = vmlaq_n_f32(b, vaddq_f32(vld1q_f32(old+4), vld1q_f32(recent+4)), w);
            c = vmlaq_n_f32(c, vaddq_f32(vld1q_f32(old+8), vld1q_f32(recent+8)), w);
            d = vmlaq_n_f32(d, vaddq_f32(vld1q_f32(old+12), vld1q_f32(recent+12)), w);
        }
        vst1q_f32(sums+2*i, a);
        vst1q_f32(sums+2*i+4, b);
        vst1q_f32(sums+2*i+8, c);
        vst1q_f32(sums+2*i+12, d);
    }
}

static void render_block(ImWaveRendererState *r, float *dst, int n)
{
    // One source frame lasts 320 phase units and one output frame uses
    // 147. Index zero refers to the last source frame of the prior block.
    int phase = PHASES - r->repeatRemaining;
    int count = (phase + STEP*(n-1)) / PHASES;
    float x[2*(HISTORY+INPUT+8)] = {0};
    float sums[2*(INPUT+8)];
    memcpy(x, r->firHistory, 2*HISTORY*sizeof(float));
    for (int i = 0; i < count; ++i) {
        float *sample = x + 2*(HISTORY+i);
        wave_renderer_read_source_frame(r, sample, sample+1);
    }
    memcpy(r->firHistory, x+2*count, 2*HISTORY*sizeof(float));
    r->repeatRemaining = (count+1)*PHASES - (phase + n*STEP);
    // Keep consuming the queue during silence. Skip work only once the
    // filter tail is also silent. Leave any MIDI already in dst untouched.
    static const float silent[2*(HISTORY+INPUT)] = {0};
    if (!memcmp(x, silent, 2*(HISTORY+count)*sizeof(float))) return;
    // The following half-band sum uses no future input (tap zero is zero).
    if (r->waveFilterEnabled) side_taps(r, x, sums, count+2);
    for (int i = 0; i < n; ++i, phase += STEP) {
        int j = phase / PHASES;
        int odd = (phase % PHASES) >= PHASES/2;
        float frac = (phase % (PHASES/2)) * (2.f / PHASES);
        float32x2_t a, b;
        if (r->waveFilterEnabled) {
            // At the two half-sample positions the center tap selects
            // input j-32 and j-31 respectively, relative to x[63].
            float w = r->firCenterCoefficient;
            a = vmla_n_f32(vld1_f32(sums+2*j), vld1_f32(x+2*(j+31+odd)), w);
            b = vmla_n_f32(vld1_f32(sums+2*(j+odd)), vld1_f32(x+2*(j+32)), w);
        } else {
            // Delay the held signal by one 44.1 kHz sample to avoid lookahead.
            a = vld1_f32(x+2*(j+HISTORY-2+odd));
            b = vld1_f32(x+2*(j+HISTORY-1));
        }
        float32x2_t wave = vmla_n_f32(a, vsub_f32(b, a), frac);
        vst1_f32(dst+2*i, vadd_f32(vld1_f32(dst+2*i), wave));
    }
}

void ImWaveRenderer_PullSamples(imuse_t *im, float *dst, int frames)
{
    ImWaveRendererState *r = &im->wave_renderer;
    if (r->outputSampleRate != 48000 || r->waveSampleRate != 22050) {
        reference_pull(im, dst, frames);
        return;
    }
    if (!r->initialized || !dst || frames <= 0) return;
    int filter = atomic_load_explicit(&r->requestedFilter, memory_order_relaxed);
    if (filter != r->waveFilterEnabled) {
        r->waveFilterEnabled = filter;
        memset(r->firHistory, 0, sizeof r->firHistory);
    }
    while (frames > 0) {
        int n = frames > BLOCK ? BLOCK : frames;
        render_block(r, dst, n);
        dst += 2*n;
        frames -= n;
    }
}
