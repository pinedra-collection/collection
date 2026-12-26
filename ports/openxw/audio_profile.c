// Diagnostic builds only. Measure thread CPU time, excluding time asleep
// and time spent running other threads. The wave cost is part of iMUSE.
#include "audio_profile.h"
#include <imuse/commands.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>

static atomic_uint pull_us, render_us, wave_us, advance_us, frames, active_blocks, pulls;
uint64_t audio_cpu_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

static void record(atomic_uint *counter, uint64_t start)
{
    atomic_fetch_add_explicit(counter, (audio_cpu_ns() - start + 500) / 1000, memory_order_relaxed);
}

void audio_record_pull(uint64_t start, const uint8_t *pcm, int bytes)
{
    record(&pull_us, start);
    atomic_fetch_add_explicit(&pulls, 1, memory_order_relaxed);
    for (int i = 0; i < bytes; ++i) {
        if (pcm[i]) {
            atomic_fetch_add_explicit(&active_blocks, 1, memory_order_relaxed);
            break;
        }
    }
    atomic_fetch_add_explicit(&frames, bytes / 4, memory_order_relaxed);
}

void __real_imuse_advance(imuse_t *, int32_t);
void __wrap_imuse_advance(imuse_t *im, int32_t us)
{
    uint64_t start = audio_cpu_ns();
    __real_imuse_advance(im, us);
    record(&advance_us, start);
}

void __real_imuse_mix_s16(imuse_t *, int16_t *, int);
void __wrap_imuse_mix_s16(imuse_t *im, int16_t *out, int n)
{
    uint64_t start = audio_cpu_ns();
    __real_imuse_mix_s16(im, out, n);
    record(&render_us, start);
}

void __real_ImWaveRenderer_PullSamples(imuse_t *, float *, int);
void __wrap_ImWaveRenderer_PullSamples(imuse_t *im, float *out, int n)
{
    uint64_t start = audio_cpu_ns();
    __real_ImWaveRenderer_PullSamples(im, out, n);
    record(&wave_us, start);
}

void audio_report(double seconds)
{
    double scale = 1.0 / (1000 * seconds);
    fprintf(stderr, "Audio CPU ms/s: advance %.2f, render %.2f (wave %.2f), callback %.2f, output %.0f Hz\n",
            atomic_exchange(&advance_us, 0) * scale, atomic_exchange(&render_us, 0) * scale,
            atomic_exchange(&wave_us, 0) * scale, atomic_exchange(&pull_us, 0) * scale,
            atomic_exchange(&frames, 0) / seconds);
    fprintf(stderr, "Audio output: %u/%u non-silent blocks, %llu total stream underruns\n",
            atomic_exchange(&active_blocks, 0), atomic_exchange(&pulls, 0),
            (unsigned long long)audio_underruns());
}
