#include "pcm48.h"
#include "internal/state.h"
#include <assert.h>
#include <stdatomic.h>
#include <math.h>
#include <stdio.h>
#include <opl3.h>
#include <string.h>

// The unmodified wave renderer is still used for 44100 Hz.
static imuse_t original, direct;
static float samples[2*44101], actual[2*48000];

static void render(imuse_t *im, int rate, int filter, float *out, int frames)
{
    im->commands.config = (ImuseConfig){.waveSpeed = 1, .outputSampleRate = rate,
        .waveOutputFilter = filter ? IMUSE_WAVE_OUTPUT_FILTER_SB16 : IMUSE_WAVE_OUTPUT_FILTER_NONE};
    assert(ImWaveRenderer_Init(im) == 0);
    ImWaveRendererState *r = &im->wave_renderer;
    uint32_t seed = 12;
    int written = 0;
    for (int i = 0; i < frames; ) {
        while (ImWaveRenderer_AcquireProduceFrame(im, NULL)) {
            for (int j = 0; j < IM_WAVERENDERER_HALF_BYTES; ++j) {
                seed = seed * 1664525u + 1013904223u;
                r->outDesc.buffer[j] = 64 + (seed >> 25);
            }
            written += IM_WAVERENDERER_HALF_BYTES/2;
            ImWaveRenderer_CommitProduceFrame(im);
        }
        // Exercise fractional phases across uneven callback boundaries.
        int n = 1 + (i*37 % 511);
        if (n > frames-i) n = frames-i;
        for (int k = 0; k < n*2; ++k) out[2*i+k] = rate == 48000 ? .125f : 0;
        ImWaveRenderer_PullSamples(im, out+2*i, n);
        i += n;
    }
    int consumed = written - atomic_load(&r->filledHalves)*IM_WAVERENDERER_HALF_BYTES/2 + r->consumeOffset/2;
    assert(consumed == (rate == 48000 ? 22050 : 22051));
    assert(ImWaveRenderer_Deinit(im) == 0);
}

static void compare(int filter)
{
    render(&original, 44100, filter, samples, 44101);
    render(&direct, 48000, filter, actual, 48000);
    float max_error = 0;
    for (int i = 0; i < 48000; ++i) {
        int j = i*147/160 - !filter;
        float frac = (i*147 % 160) / 160.f;
        for (int ch = 0; ch < 2; ++ch) {
            float a = j < 0 ? 0 : samples[2*j+ch], b = samples[2*(j+1)+ch];
            float expected = .125f + a + frac * (b-a);
            float err = fabsf(expected - actual[2*i+ch]);
            assert(isfinite(err));
            if (max_error < err) max_error = err;
        }
    }
    printf("SB16 %s: 22050 -> 48000 stereo frames, max error %.5f S16 units\n",
           filter ? "on" : "off", max_error*32768);
    assert(max_error < 1.f/32768);
}

// Silence must still drain the input ring, keep phase and preserve MIDI.
// Exercise the same path again after a live filter change and underrun.
static void silent(void)
{
    direct.commands.config = (ImuseConfig){.waveSpeed = 1, .outputSampleRate = 48000};
    assert(ImWaveRenderer_Init(&direct) == 0);
    ImWaveRendererState *r = &direct.wave_renderer;
    assert(ImWaveRenderer_AcquireProduceFrame(&direct, NULL));
    memset(r->outDesc.buffer, 128, IM_WAVERENDERER_HALF_BYTES);
    ImWaveRenderer_CommitProduceFrame(&direct);
    for (int i = 0; i < 2*1600; ++i) actual[i] = .25f;
    ImWaveRenderer_PullSamples(&direct, actual, 320);
    assert(r->consumeOffset == 147*2);
    assert(imuse_set_wave_output_filter(&direct, IMUSE_WAVE_OUTPUT_FILTER_SB16) == 0);
    ImWaveRenderer_PullSamples(&direct, actual+640, 1280);
    assert(!atomic_load(&r->filledHalves));
    for (int i = 0; i < 2*1600; ++i) assert(actual[i] == .25f);
    assert(ImWaveRenderer_Deinit(&direct) == 0);
}

void XwOPL2_GenerateStereo(opl3_chip *, int16_t *);

static void compare_adlib(int rate)
{
    static opl3_chip chip[2];
    const int slots[] = {0, 1, 2, 8, 9, 10, 16, 17, 18};
    for (int c = 0; c < 2; ++c) {
        OPL3_Reset(&chip[c], rate);
        for (int i = 0; i < 9; ++i) {
            for (int op = slots[i]; op <= slots[i]+3; op += 3) {
                OPL3_WriteRegBuffered(&chip[c], 0x20+op, 0x61);
                OPL3_WriteRegBuffered(&chip[c], 0x60+op, 0xf2);
                OPL3_WriteRegBuffered(&chip[c], 0x80+op, 0x35);
            }
            OPL3_WriteRegBuffered(&chip[c], 0xc0+i, i);
            OPL3_WriteRegBuffered(&chip[c], 0xa0+i, 60+i*20);
            OPL3_WriteRegBuffered(&chip[c], 0xb0+i, 0x31);
        }
    }
    int audible = 0;
    for (int i = 0; i < rate; ++i) {
        if (i && i % 2000 == 0) {
            for (int c = 0; c < 2; ++c)
                OPL3_WriteRegBuffered(&chip[c], 0xb0+(i/2000)%9, i%4000 ? 0x11 : 0x32);
        }
        int16_t a[2], b[2];
        OPL3_GenerateResampled(&chip[0], a);
        XwOPL2_GenerateStereo(&chip[1], b);
        assert(a[0] == b[0] && a[1] == b[1]);
        audible += a[0] || a[1];
    }
    assert(audible > rate/2);
    printf("AdLib: all %d stereo frames matched OPL3\n", rate);
}

int main(void)
{
    compare_adlib(48000);
    compare_adlib(44100);
    silent();
    compare(1);
    compare(0);
    float mix[10] = {1,2};
    const int16_t pcm[] = {6,8,10,12,14,16,2,4};
    const float expected[] = {2,4,3,4,5,6,0,0,0,0};
    uint64_t base = (1ULL<<34) + 3;
    assert(mix_stereo48(mix, 5, pcm, 4, base, base+3, .5f) == 3);
    assert(mix_stereo48(mix, 5, pcm, 4, base, base, 1) == 0);
    assert(!memcmp(mix, expected, sizeof mix));
    puts("Wrapped, empty and short 48 kHz queues passed");
    return 0;
}
