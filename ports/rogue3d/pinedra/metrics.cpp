#include "video.h"
#include "options.h"
#include "pinedra_gl.h"
#include <algorithm>
#include <cstdio>
#include <time.h>

int benchmark;

namespace {
constexpr int window = 120;
struct Sample {
    uint64_t time[StageCount];
    uint64_t duration[window];
    pnd_gl_stats base;
    uint64_t cpu;
    int width, height;
    int count;
};

Sample sample;
uint64_t last;
uint64_t begin;
uint64_t cpu_begin;
ProfileStage stage;
bool enabled;
int frame;
uint64_t flight[BenchmarkFrames];

uint64_t ticks(clockid_t clock = CLOCK_MONOTONIC) {
    timespec t;
    clock_gettime(clock, &t);
    return uint64_t(t.tv_sec)*1000000000 + t.tv_nsec;
}
}

void profile_begin() {
    enabled = benchmark || mister::options.load().profile == 2;
    if (!enabled) {
        sample.count = 0;
        return;
    }

    if (!sample.count || sample.width != mister_width || sample.height != mister_height) {
        sample = {};
        sample.width = mister_width;
        sample.height = mister_height;
        sample.base = *pnd_gl_get_stats();
    }

    stage = Simulation;
    cpu_begin = ticks(CLOCK_THREAD_CPUTIME_ID);
    begin = last = ticks();
}

void profile_stage(ProfileStage next) {
    if (!enabled || stage == next)
        return;

    const auto now = ticks();
    sample.time[stage] += now - last;
    last = now;
    stage = next;
}

void profile_end() {
    ++frame;
    if (!enabled)
        return;

    profile_stage(Simulation);
    enabled = false;
    sample.cpu += ticks(CLOCK_THREAD_CPUTIME_ID) - cpu_begin;
    const auto duration = last - begin;
    sample.duration[sample.count++] = duration;

    if (benchmark && frame <= BenchmarkFrames) {
        flight[frame - 1] = duration;

        if (frame == BenchmarkFrames) {
            uint64_t sum = 0;

            for (auto v : flight)
                sum += v;

            std::sort(flight, flight + BenchmarkFrames);
            printf("[benchmark] flight=%s frames=%d fps=%.2f mean=%.2f p95=%.2f p99=%.2f max=%.2f\n",
                   benchmark == BenchmarkTurn ? "turn" : "straight",
                   frame,frame*1e9/sum,sum/(frame*1e6),flight[frame*95/100-1]/1e6,
                   flight[frame*99/100-1]/1e6,flight[frame-1]/1e6);
        }
    }

    if (sample.count != window)
        return;

    const auto &s = *pnd_gl_get_stats();
    const auto &b = sample.base;
    auto ms = [](ProfileStage i) { return sample.time[i] / (window*1e6); };
    uint64_t total = 0;
    for (auto v : sample.duration)
        total += v;

    std::sort(sample.duration, sample.duration + window);
    printf("[perf] frame=%d %dx%d fps=%.2f mean=%.2f p95=%.2f max=%.2f "
           "sim=%.2f scene=%.2f geometry=%.2f terrain=%.2f present=%.2f "
           "draws=%.1f tris=%.1f binds=%.1f uploads=%.1f short=%u dropped=%llu overflow=%u\n",
           frame,sample.width,sample.height,window*1e9/total,total/(window*1e6),
           sample.duration[window*95/100-1]/1e6,sample.duration[window-1]/1e6,
           ms(Simulation),ms(Scene)+ms(Scan)+ms(Collect)+ms(Lod),
           ms(Geometry)+ms(Sprites)+ms(Layers),ms(Terrain),ms(Present),
           double(s.draws-b.draws)/window,double(s.triangles_in-b.triangles_in)/window,
           double(s.tex_binds-b.tex_binds)/window,double(s.tex_uploads-b.tex_uploads)/window,
           s.short_queues-b.short_queues,(unsigned long long)(s.vtx_dropped-b.vtx_dropped),s.bin_overflow);
    printf("[render] frame=%d cpu=%.2f scene_other=%.2f scan=%.2f collect=%.2f lod=%.2f "
           "models=%.2f sprites=%.2f layers=%.2f out=%.1f clipped=%.1f vertex_kib=%.1f "
           "upload_kib=%.1f heap_waits=%u unsupported=%llu\n",
           frame,sample.cpu/(window*1e6),ms(Scene),ms(Scan),ms(Collect),ms(Lod),
           ms(Geometry),ms(Sprites),ms(Layers),double(s.triangles_out-b.triangles_out)/window,
           double(s.clipped-b.clipped)/window,(s.vertex_bytes-b.vertex_bytes)/(window*1024.),
           (s.tex_upload_bytes-b.tex_upload_bytes)/(window*1024.),s.tex_heap_waits-b.tex_heap_waits,
           (unsigned long long)(s.unsupported-b.unsupported));
    sample.count = 0;
}
