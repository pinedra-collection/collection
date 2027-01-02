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
enum { GaugeDigit = 0x10000000 };
enum ProfileStage {
    Simulation, Scene, Scan, Collect, Lod, Geometry, Terrain, Sprites, Layers, Present, StageCount
};
void profile_begin(void);
void profile_stage(enum ProfileStage next);
void profile_end(void);
enum { BenchmarkStraight = 1, BenchmarkTurn = 2, BenchmarkFrames = 600 };
extern int benchmark;

enum { MissionComplete = 1, MissionFailed = 2, MissionGameOver = 3 };
typedef struct {
    unsigned outcome, seconds, shots, hits, accuracy, kills, saved, bonus, medal;
} MissionResult;

enum { StoryCount = 16, MissionCount = 19, CraftCount = 9, CraftUpgrades = 0x3fc00 };
typedef struct {
    unsigned completed, upgrades;
    unsigned char medals[MissionCount];
} CampaignData;

void campaign_apply(const CampaignData *save);
unsigned mission_crafts(int level);
int mission_default(int level);
MissionResult mission_start(int level, int craft, CampaignData *save);

#ifdef __cplusplus
}
#endif
