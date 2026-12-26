#pragma once

#ifdef __cplusplus
extern "C" {
#endif

extern int mister_width;
extern int mister_height;
static inline float horizontal_scale(void)
{
    return mister_width * 0.75f / mister_height;
}

enum { HudLeft=0x10000000, HudRight=0x20000000, HudWipe=0x40000000 };
enum ProfileStage {
    Simulation, Scene, Scan, Collect, Lod, Geometry, Terrain, Sprites, Layers, Present, StageCount
};
void profile_begin(void);
void profile_stage(enum ProfileStage next);
void profile_end(void);
enum { BenchmarkStraight = 1, BenchmarkTurn = 2, BenchmarkFrames = 600 };
extern int benchmark;

#ifdef __cplusplus
}
#endif
