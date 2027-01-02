#include "rs3d_decls.h"
#include "video.h"

extern void prepare_host(void);

extern int find_asset(const char *);
extern uint asset_size(const char *);
extern int read_asset(int id, uint off, uint n, void *dst);
extern void *calloc(uint, uint);

void *gsys_malloc(uint n, ushort flags) { return n ? calloc(1,n) : NULL; }
void gsys_free(void *p) { free(p); }
void gsys_memcpy(void *dst, void *src, uint n) { memcpy(dst,src,n); }
uint gsys_GetFreeMemory(void) { return 64 << 20; }
int gsys_ProbeResource(int f, char *name) { return find_asset(name) != 0; }
uint gsys_GetResourceLength(int f, char *name) { return asset_size(name); }
uint gsys_GetResourceDataLength(int f, char *name) { return asset_size(name); }
int gsys_LoadResource(int t, gsys_reply *r, int f, char *name, ushort flags)
{
    int id = find_asset(name);
    return id;
}
bool gsys_GetData(int t, gsys_reply *r, int id, uint off, uint n, void *dst)
{
    return read_asset(id,off,n,dst);
}
bool gsys_UnloadResource(int t, int h) { return false; }
int Random(int range) { return range > 0 ? rand() % range : 0; }
char *_strupr(char *s)
{
    for (char *p=s; *p; ++p)
        if (*p>='a' && *p<='z') *p -= 32;
    return s;
}

extern float frame_time(void);
extern unsigned long long controls(float *turn, float *pitch, float dt);
extern void S30Display_EndFrame(void);
extern void init_draw(void);
float hal_GetViewAspect(hal_view *view)
{
    return (float)mister_width / mister_height;
}
bool hal_InitMesh(hal_mesh *m) { m->draw_state=0; return true; }
bool hal_GetFrameStats(hal_frame_stats *stats)
{
    profile_begin();
    hal_display_height = mister_height;
    hal_screen_width = mister_width;
    stats->elapsed=frame_time();
    return true;
}

bool hal_RenderFrame(void)
{
    if (game_loop_frames % 150==0)
        printf("frame %d pos %g %g %g shots %d time %.2f weapon=%u ammo=%u\n",game_loop_frames,players[0].craft.matrix.pos[0],players[0].craft.matrix.pos[1],players[0].craft.matrix.pos[2], current_level_stats.ShotsFired,level_time,current_game.Weapon,weapons2_GetAmmo());

    extern void sound_stats(void);
    if (game_loop_frames%300==0)
        sound_stats();

    profile_stage(Present);
    S30Display_EndFrame();
    profile_end();
    if (benchmark && game_loop_frames >= BenchmarkFrames)
        game_loop_flags |= 0x40;
    return true;
}

static float logo_scale_x, logo_scale_y;

void title_start(void)
{
    prepare_host();
    init_draw();
    hal_driver=1;
    /* HUD coordinates stay at 640x480. The renderer widens the view and anchors the HUD. */
    hal_aspect = 4.0f / 3.0f;
    hal_screen_width = mister_width;
    hal_display_height = mister_height;
    srand(1);
    load_save_ResetGameState();
    load_save_ResetLives();
    TextResource_LoadText("front_TXT");
    LayerPool=layer_util_CreatePool(32);
    fonts_LoadFont(LayerPool,5,13,32);
    fonts_AddLayersToPool(5,20);
    fonts_SetFormat(2,640,0);
    title_InitLogo();
    const layer *logo = backdrop_GetLayer(Logo);
    logo_scale_x = logo->scale_x;
    logo_scale_y = logo->scale_y;

    layer_util_SetLayerPriority(LayerPool,&LogoShadowLayer,33);
    layer_util_SetLayerPriority(LayerPool,fonts_GetLayer(5,8),15);
    layer_util_SetLayerVisible(LayerPool,backdrop_GetLayer(SkywalkerHead),true);
    backdrop_GetLayer(SkywalkerHead)->a=255;
    title_SetupMenuData(0,0,0);
    printf("console menu %s / %s\n",MenuData.Entry[0],MenuData.Entry[1]);
}

void title_draw(int row,float dt)
{
    if (MenuData.Selected!=row)
        MenuData.HiliteOffset=0;

    MenuData.Selected=row;
    frame_time_Begin(dt);
    title_UpdateMenu(&MenuData,dt,1,true,true);

    // Keep the left edge fixed so the right emblem clears the portrait in 4:3.
    layer *logo = backdrop_GetLayer(Logo);
    const float scale = mister_width * 3 == mister_height * 4 ? .82f : 1.f;
    logo->scale_x = LogoShadowLayer.scale_x = logo_scale_x * scale;
    logo->scale_y = LogoShadowLayer.scale_y = logo_scale_y * scale;

    layer_util_SetLayerVisible(LayerPool,logo,true);
    layer_util_SetLayerVisible(LayerPool,&LogoShadowLayer,true);
    logo->a=255;
    LogoShadowLayer.a=128;
    View.width=640;
    View.height=480;
    View.center_x=320;
    View.center_y=240;
    View.fov=45;
    View.near_clip=.1171875f;
    View.far_clip=93.75f;
    View.front_layers=layer_util_LinkVisibleLayers(LayerPool);
    hal_DrawView(&View);
}

void campaign_apply(const CampaignData *save)
{
    current_progress.game_started = 1;
    current_progress.max_level = 0;

    for (int i = 0; i < MissionCount; ++i) {
        current_progress.level_medals[i] = save->medals[i];
        if (save->completed & (1u << i))
            current_progress.max_level = i + 1;
    }

    current_game.Options[0] |= save->upgrades;
    current_progress.rank[0] = medals_GetRank(current_progress.level_medals);
    main_frontend_AwardMedalBonuses(current_progress.level_medals);
}

unsigned mission_crafts(int level)
{
    return main_frontend_GetUnlockedCraftMask(level) & ((1u << CraftCount) - 1);
}

int mission_default(int level)
{
    return main_frontend_level_crafts[level];
}

MissionResult mission_start(int level, int craft, CampaignData *save)
{
    TextResource_Free();
    fonts_UnloadFont(5);
    layer_util_DestroyPool(LayerPool);
    hal_DeleteAllMaterials();
    extern void scene_textures(void);
    scene_textures();
    current_game.Level = level;
    current_game.Craft = craft;
    current_game.Weapon = main_frontend_GetCraftWeapon(current_game.Level, current_game.Craft, 0);
    game_loop_first_attempt=true;
    params_InitLevel();
    GameLoop_InitLevel();
    printf("level initialized\n");
    GameLoop_Run();
    const unsigned outcome = current_progress.outcome;
    level_stats *stats = &current_level_stats;
    printf("mission ended outcome=%u time=%.2f shots=%u\n", outcome, level_time, stats->ShotsFired);

    if (outcome != MissionComplete && outcome != MissionFailed && outcome != MissionGameOver)
        return (MissionResult){0};

    // Collect the tally before the launcher replaces the engine and its level data.
    stats->Time = (unsigned)game_time;
    level_script_CalculateFriendliesSaved();
    unsigned medal = 0;

    if (outcome == MissionComplete && asset_size("medal_info") >= MissionCount * 3 * sizeof(*RawRequirements)) {
        medals_LoadRequirements();
        medal = medals_GetMedal(current_game.Level, stats);
    }

    if (outcome == MissionComplete) {
        load_save_AwardLevelUpgrade(level);
        save->upgrades = current_game.Options[0] & CraftUpgrades;
        save->completed |= 1u << level;

        if (medal <= 3 && medal > save->medals[level])
            save->medals[level] = medal;
    }

    return (MissionResult){outcome, stats->Time, stats->ShotsFired, stats->ShotsHit,
                           medals_GetAccuracy(stats), stats->Kills, stats->FriendliesSaved, stats->Bonus, medal};
}

static float held[KEYFN_MAX];
static int locked[KEYFN_MAX];
float controller_GetHoldTime(int player, keyfn fn) { return held[fn]; }
int controller_IsPressed(int player, keyfn fn) { return !locked[fn] && held[fn]>0; }
int controller_LockButton(int player, keyfn fn) { return locked[fn]=1; }
void controller_SetHoldTime(int player, keyfn fn, int time) { held[fn]=time; }
int controller_UnlockButton(int player, keyfn fn) { return locked[fn]=0; }
void controller_Update(float dt)
{
    unsigned long long bits=controls(&axis_values[0][AXISFN_TURN], &axis_values[0][AXISFN_PITCH], dt);

    if (bits>>63)
        game_loop_flags |= 0x40;

    for (int i=0;i<KEYFN_MAX;i++) {
        if (bits & (1ull<<i)) {
            held[i]+=dt;
        } else {
            held[i]=0;
            locked[i]=0;
        }
    }
}
