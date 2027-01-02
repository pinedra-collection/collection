#include <aeron/aeron.h>
#include "menu.h"
#include "gl98.h"
#include "effects.h"
#include "panel.h"
#include "xw_runtime/config/config.h"
#include "xw_runtime/config/preference_apply.h"
#include "xw_runtime/config/preferences.h"
#include "xw_runtime/input/capture.h"
#include "xw_runtime/input/input_bridge.h"
#include "xw_runtime/runtime/port.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define SET(dst, ...) snprintf(dst, sizeof(dst), __VA_ARGS__)
#define PAD(name) (1u << AERON_GAMEPAD_BUTTON_##name)
#define KEY(name) in->key_pressed[AERON_KEY_##name]
enum { NORMAL, LISTEN, CONFLICT, RESET, QUIT, SAVE_FAILED, EXIT_FAILED, ERROR_BOX };
enum { ENGINE, TIMING, FRONTEND, INFLIGHT, INTRO, TRANSITIONS, SUBTITLES, CLASSIC,
       COLLISIONS, INVULNERABLE, AMMO, LASERS, CLOSE, EXIT_GAME,
       RENDERER, RESOLUTION, ASSET_FILTER, MIPMAPS, BRIGHTNESS, BACKDROPS, STARS, DEBRIS, GLOW, FIGHTERS, SHIPS, STATION,
       MUSIC, MUSIC_VOL, SFX, SFX_VOL, SPEECH, ENGINE_SFX, ENGINE_VOL, FILTER,
       MOUSE, MOUSE_MODE, MOUSE_SPEED, MOUSE_Y, DEFAULTS, EFFECT=80, AXIS=100, INVERT=110,
       DEADZONE=120, BIND=200 };
typedef struct { int id; const char *label; char value[96]; } Row;
static struct {
    int open, mode, page, selected, first, count, model, changed, armed;
    int x,y,cursor;
    int modern, renderer_edited, bilinear, output, mipmaps;
    unsigned effects;
    uint64_t repeat;
    int held;
    char error[1024], source[48];
    AeronControllerDigitalSource pad;
    AeronKeyChord key;
    XwInputAction previous;
    XwSettings draft;
    Row rows[XW_INPUT_ACTION_COUNT+24];
} m;
static const struct { const char *key,*name,*help; } effects[FX_COUNT]={
    [FX_SMOOTH]={"pinedra.cockpit_smoothing","Cockpit smoothing","Smooth checkerboard shading on cockpit art."},
    [FX_EXHAUST]={"pinedra.exhaust","Exhaust halos","Add soft light around visible engines."},
    [FX_LIGHTS]={"pinedra.lights","Weapon lighting","Lasers and explosions light nearby hulls."},
    [FX_SPECULAR]={"pinedra.specular","Hull highlights","Reflect sunlight on ship surfaces."},
    [FX_STARS]={"pinedra.stars","Star halos","Add a soft fringe to bright stars."},
    [FX_LASERS]={"pinedra.cool_lasers","Lasers","Cool adds white cores and tapered colored tails."},
    [FX_HYPER]={"pinedra.hyperspace","Hyperspace tunnel","Draw a moving blue tunnel during jumps."},
};
// Supported 4:3 modes, shared by startup and live settings changes.
static const int heights[]={480,540,600,720,960,1080};
enum { OUTPUT_COUNT=sizeof heights/sizeof *heights, DEFAULT_OUTPUT=3 };
static int saved_output(void)
{
    const char *collection=getenv("XW_COLLECTION_HEIGHT");
    int fallback=collection ? 0 : DEFAULT_OUTPUT;
    int default_height=collection ? atoi(collection) : heights[fallback];
#ifdef XW_CAPTURE
    // A requested capture size should still exercise a fresh profile.
    if(getenv("XW_HEIGHT")) default_height=atoi(getenv("XW_HEIGHT"));
#endif
    int64_t h=AeronConfigFile_GetInt(XwConfig_UserDocument(),XW_HEIGHT_KEY,default_height);
    for(int i=0;i<OUTPUT_COUNT;i++) if(heights[i]==h) return i;
    return fallback;
}
void menu_load_output(void)
{
    gl98_height=heights[saved_output()];
    gl98_width=gl98_height*4/3;
}
int menu_asset_filter(void)
{
    const AeronConfigFile *doc=XwConfig_UserDocument();
    return AeronConfigFile_GetBool(doc,XW_ASSET_FILTER_KEY,
                                   AeronConfigFile_GetBool(doc,"pinedra.bilinear_menus",1));
}

static const char *const mip_names[GL98_MIP_COUNT]={"Pinedra","Fast","Smooth"};
// Older profiles only store effects that were changed. Missing keys there
// still mean Off. Seed the in-memory document so even an unrelated first
// save keeps the new defaults, and --check-installation stays read-only.
int menu_seed_effects(char *error, size_t capacity)
{
    AeronConfigFile *doc=NULL;
    AeronConfigError detail={0};
    if(!AeronConfigFile_Clone(XwConfig_UserDocument(),&doc,&detail))
        return XwSettings_FileError(&detail,error,capacity);
    for(int i=0;i<FX_COUNT;i++) {
        if(!AeronConfigFile_SetBool(doc,effects[i].key,1,&detail)) {
            AeronConfigFile_Destroy(doc);
            return XwSettings_FileError(&detail,error,capacity);
        }
    }
    int ok=XwConfig_UpdateUser(doc,0,error,capacity);
    AeronConfigFile_Destroy(doc);
    return ok;
}

void menu_load_effects(void)
{
    int64_t mode=AeronConfigFile_GetInt(XwConfig_UserDocument(),XW_MIPMAPS_KEY,GL98_MIP_FAST);
    gl98_mipmaps=mode>=0 && mode<GL98_MIP_COUNT ? (int)mode : GL98_MIP_FAST;
    fprintf(stderr,"OpenXW: 3D mipmaps %s\n",mip_names[gl98_mipmaps]);
    fx_mask=0;
    for(int i=0;i<FX_COUNT;i++)
        if(AeronConfigFile_GetBool(XwConfig_UserDocument(),effects[i].key,0)) fx_mask|=1u<<i;
    fprintf(stderr,"OpenXW: Modern effects mask 0x%02x\n",fx_mask);
}
static const char *const axis_name[]={"Yaw","Pitch","Roll","Throttle"};
static const char *const sources[]={"None","Left X","Left Y","Right X","Right Y","L2","R2"};
static const char *const buttons[]={"A","B","X","Y","Select","Guide","Start","L3","R3",
    "L1","R1","Up","Down","Left","Right"};
static const char *on(int v) { return v ? "On" : "Off"; }
static int wrap(int value,int n) { return (value%n+n)%n; }
static int clamp(int x,int a,int b) { return x<a?a:x>b?b:x; }
static int dos_available(void) { return XwStorage_HasInstallation(XW_GAME_VERSION_94); }
static int both_frontends(void) { return dos_available() && XwStorage_HasInstallation(XW_GAME_VERSION_98); }
static const char *dos_label(void) { return editions_has_cd() ? "1994 CD" : "DOS / 1993"; }
static XwControllerProfile *pad(void)
{
    return m.model < 0 ? NULL : &m.draft.controller.models[m.model].profile;
}

int menu_apply(const XwSettings *draft, int save, int modern, char *error, size_t capacity)
{
    AeronConfigFile *doc=NULL;
    AeronConfigError detail={0};
    if (!XwControllerOptions_Validate(&draft->controller,error,capacity)) return 0;
    if (!AeronConfigFile_Clone(XwConfig_UserDocument(),&doc,&detail))
        return XwSettings_FileError(&detail,error,capacity);
    if (modern>=0 && !AeronConfigFile_SetBool(doc,XW_MODERN_KEY,modern,&detail)) {
        AeronConfigFile_Destroy(doc);
        return XwSettings_FileError(&detail,error,capacity);
    }
    if (save && m.output!=saved_output() &&
        !AeronConfigFile_SetInt(doc,XW_HEIGHT_KEY,heights[m.output],&detail)) {
        AeronConfigFile_Destroy(doc);
        return XwSettings_FileError(&detail,error,capacity);
    }
    if (save && m.bilinear!=menu_asset_filter() &&
        !AeronConfigFile_SetBool(doc,XW_ASSET_FILTER_KEY,m.bilinear,&detail)) {
        AeronConfigFile_Destroy(doc);
        return XwSettings_FileError(&detail,error,capacity);
    }
    if (save && m.mipmaps!=gl98_mipmaps &&
        !AeronConfigFile_SetInt(doc,XW_MIPMAPS_KEY,m.mipmaps,&detail)) {
        AeronConfigFile_Destroy(doc);
        return XwSettings_FileError(&detail,error,capacity);
    }
    for(int i=0;save && i<FX_COUNT;i++) {
        unsigned bit=1u<<i;
        if(((m.effects^fx_mask)&bit) &&
           !AeronConfigFile_SetBool(doc,effects[i].key,!!(m.effects&bit),&detail)) {
            AeronConfigFile_Destroy(doc);
            return XwSettings_FileError(&detail,error,capacity);
        }
    }
    int ok=XwSettings_WriteDocument(doc,draft,XwConfig_Settings(),XwConfig_DefaultSettings(),error,capacity)
           && XwConfig_UpdateUser(doc,save,error,capacity);
    AeronConfigFile_Destroy(doc);
    return ok;
}

static void row(int id,const char *label,const char *value)
{
    Row *r=&m.rows[m.count++];
    r->id=id;
    r->label=label;
    SET(r->value,"%s",value);
}
static void number(int id,const char *label,int n,int percent)
{
    char v[20];
    SET(v,"%d%s",n,percent?"%":"");
    row(id,label,v);
}
static void pad_name(char *name,size_t n,AeronControllerDigitalSource src)
{
    if (src.kind==AERON_CONTROLLER_DIGITAL_BUTTON)
        snprintf(name,n,"%s",src.index<15?buttons[src.index]:"Button");
    else if(src.index<6)
        snprintf(name,n,"%s%s",sources[src.index+1],src.index>=4?"":
                 src.kind==AERON_CONTROLLER_DIGITAL_AXIS_NEGATIVE?"-":"+");
    else snprintf(name,n,"Other");
}

static void bindings(void)
{
    XwControllerProfile *p=pad();
    XwKeyboardBindings *k=&m.draft.keyboard;
    for(int a=1;a<XW_INPUT_ACTION_COUNT;a++) {
        if(!XwInputActions_Visible(a) || a==XW_INPUT_ACTION_ESCAPE) continue;
        char value[96]="", name[64];
        size_t count=m.page==PAGE_PAD?p->binding_count:k->count;
        for(size_t j=0;j<count;j++) {
            if(m.page==PAGE_PAD) {
                if(p->bindings[j].action!=a) continue;
                pad_name(name,sizeof name,p->bindings[j].source);
            } else {
                if(k->bindings[j].action!=a) continue;
                XwKeyboardMapping_FormatSource(name,sizeof name,k->bindings[j].source);
            }
            size_t len=strlen(value);
            snprintf(value+len,sizeof value-len,"%s%s",len?" / ":"",name);
        }
        row(BIND+a,XwInputActions_DisplayName(a),*value?value:"-");
    }
}
static const char *classic_size(int year)
{
    return year==1998 ? "640x480" : "320x200";
}
static void renderer_row(int year)
{
    char label[32];
    if(m.modern) SET(label,"Modern");
    else SET(label,"Classic / %s",classic_size(year));
    row(RENDERER,"Renderer",label);
    int h=heights[m.output];
    SET(label,"%dx%d%s",h*4/3,h,h==1080?" (experimental)":"");
    row(RESOLUTION,"Output resolution",label);
}
static int next_year(void)
{
    const char *v=m.draft.flight_version;
    return !strcmp(v,"xw93") ? 1993 : !strcmp(v,"xw94") ? 1994 : 1998;
}
static void rows(void)
{
    m.count=0;
    XwSettings *s=&m.draft;
    XwShellPreferences *g=&s->game.preferences;
    switch(m.page) {
    case PAGE_GAME:
        row(ENGINE,"Flight engine",next_year()==1993?"1993 Floppy":
            next_year()==1994?"1994 CD":"1998 Windows");
        row(TIMING,"Flight update rate",s->flight_update_rate?"Unlocked":"Native");
        row(FRONTEND,"Menus and cutscenes",!strcmp(s->frontend_version,"xw98")?"1998":dos_label());
        row(INFLIGHT,"In-flight menus",!strcmp(s->inflight_frontend_version,"frontend")?"Follow menus":
            !strcmp(s->inflight_frontend_version,"xw98")?"1998":dos_label());
        row(INTRO,"Skip intro",on(s->skip_intro));
        row(CLOSE,"Save and return",">");
        row(EXIT_GAME,"Exit game",">");
        row(TRANSITIONS,"Transitions",on(g->transitionsEnabled));
        row(SUBTITLES,"Spoken text",on(g->spokenTextEnabled));
        row(CLASSIC,"Classic missions (1998)",on(g->classicMissions));
        row(COLLISIONS,"Collision damage",on(s->starfighter_collision_damage));
        row(INVULNERABLE,"Invulnerability",on(s->player_invulnerable));
        row(AMMO,"Unlimited ammunition",on(s->unlimited_ammunition));
        row(LASERS,"Laser convergence",on(s->laser_convergence));
        break;
    case PAGE_VIDEO:
        renderer_row(XwProfile_HasMission()?
            XwGameVersion_Year(XwProfile_MissionFlight()->version):next_year());
        row(ASSET_FILTER,"Filter on 2D assets",on(m.bilinear));
        for(int i=0;i<FX_COUNT;i++) {
            int enabled=m.effects&(1u<<i);
            const char *value=i==FX_LASERS ? (enabled?"Cool":"Normal") : on(enabled);
            row(EFFECT+i,effects[i].name,m.modern?value:"Modern only");
        }
        row(MIPMAPS,"3D mipmaps",m.modern?mip_names[m.mipmaps]:"Modern only");
        number(BRIGHTNESS,"Brightness",g->brightness,0);
        row(BACKDROPS,"Backdrops",on(g->backdropsEnabled));
        row(STARS,"Detailed starfield",on(g->highDetailStarfield));
        row(DEBRIS,"Space debris",on(g->debrisEnabled));
        row(GLOW,"Original engine glow",on(g->engineGlowEnabled));
        number(FIGHTERS,"Starfighter detail",g->starfighterDetail,0);
        number(SHIPS,"Starship detail",g->starshipDetail,0);
        number(STATION,"Death Star detail",g->deathStarDetail,0);
        break;
    case PAGE_AUDIO:
        row(MUSIC,"AdLib music",dos_available()?on(g->musicEnabled):"Needs 1993 or 1994");
        number(MUSIC_VOL,"Music volume",g->musicVolume,0);
        row(SFX,"Sound effects",on(g->sfxEnabled));
        number(SFX_VOL,"Effects volume",g->sfxVolume,0);
        row(SPEECH,"Speech",on(g->voiceEnabled));
        row(ENGINE_SFX,"Engine sounds",on(g->engineSoundEnabled));
        number(ENGINE_VOL,"Engine volume",s->player_engine_sound_volume_percent,1);
        row(FILTER,"Sound Blaster 16 filter",on(s->sb16_filter_enabled));
        break;
    case PAGE_MOUSE:
        row(MOUSE,"Mouse flight",on(s->mouse_flight));
        row(MOUSE_MODE,"Response",s->mouse_mode==XW_MOUSE_CLASSIC?"Classic":"Virtual stick");
        number(MOUSE_SPEED,"Sensitivity",s->mouse_sensitivity,0);
        row(MOUSE_Y,"Invert vertical",on(s->mouse_invert_y));
        break;
    case PAGE_PAD: {
        XwControllerProfile *p=pad();
        if (!p) { row(-1,"Connect a gamepad","Player 1"); break; }
        static const char *const invert[]={"Invert yaw","Invert pitch","Invert roll","Invert throttle"};
        static const char *const dz[]={"Yaw dead zone","Pitch dead zone","Roll dead zone"};
        for(int i=0;i<4;i++) row(AXIS+i,axis_name[i],sources[1+p->mapping.axes[i].source]);
        for(int i=0;i<4;i++) row(INVERT+i,invert[i],on(p->mapping.axes[i].invert));
        for(int i=0;i<3;i++) number(DEADZONE+i,dz[i],(int)(100*p->mapping.axes[i].deadzone+.5f),1);
        row(DEFAULTS,"Restore pad defaults",">");
        bindings();
        break;
    }
    case PAGE_KEYS:
        row(DEFAULTS,"Restore keyboard defaults",">");
        bindings();
        break;
    }
    m.selected=clamp(m.selected,0,m.count-1);
    m.first=clamp(m.first,m.selected-PANEL_ROWS+1,m.selected);
    m.first=clamp(m.first,0,m.count>PANEL_ROWS?m.count-PANEL_ROWS:0);
}
static int id(void) { return m.rows[m.selected].id; }
static void clear_action(int action)
{
    if(m.page==PAGE_PAD) {
        XwControllerProfile *p=pad();
        size_t n=0;
        for(size_t j=0;j<p->binding_count;j++)
            if(p->bindings[j].action!=action) p->bindings[n++]=p->bindings[j];
        p->binding_count=n;
    } else {
        XwKeyboardBindings *k=&m.draft.keyboard;
        for(size_t j=k->count;j>0;j--)
            if(k->bindings[j-1].action==action) XwKeyboardMapping_Remove(k,j-1);
    }
}
static void fail(const char *msg)
{
    if(msg) SET(m.error,"%s",msg);
    m.mode=ERROR_BOX;
}
static void assign(int confirm)
{
    XwInputAction a=id()-BIND;
    if(m.page==PAGE_PAD) {
        XwControllerProfile *p=pad();
        size_t j;
        for(j=0;j<p->binding_count;j++) {
            AeronControllerDigitalSource src=p->bindings[j].source;
            if(src.kind==m.pad.kind && src.index==m.pad.index) break;
        }
        if(j<p->binding_count && !confirm && p->bindings[j].action!=a) {
            m.previous=p->bindings[j].action;
            m.mode=CONFLICT;
            return;
        }
        if(j==p->binding_count) {
            if(j>=XW_CONTROLLER_BINDING_CAP) { fail("Clear a binding first"); return; }
            p->binding_count++;
        }
        p->bindings[j]=(XwInputActionBinding){.action=a,.source=m.pad};
    } else {
        XwKeyboardBindings *k=&m.draft.keyboard;
        size_t j=XwKeyboardMapping_Find(k,m.key);
        if(j!=SIZE_MAX && !confirm && k->bindings[j].action!=a) {
            m.previous=k->bindings[j].action;
            m.mode=CONFLICT;
            return;
        }
        if(j==SIZE_MAX) {
            if(k->count>=XW_KEYBOARD_BINDING_CAP) { fail("Clear a binding first"); return; }
            j=k->count++;
        }
        k->bindings[j]=(XwKeyboardBinding){.action=a,.source=m.key};
        XwKeyboardMapping_Sort(k);
    }
    m.mode=NORMAL;
}
static void listen(const AeronInputSnapshot *in)
{
    const AeronControllerSnapshot *p=in->controllers;
    if(m.page==PAGE_KEYS) {
        for(int i=0;i<in->key_event_count;i++) {
            AeronKeyEvent e=in->key_events[i];
            if(!e.down || e.repeat || AeronKey_Modifier(e.chord.key)) continue;
            if(e.chord.key==AERON_KEY_F11 || !XwKeyboardMapping_SourceValid(e.chord)) { fail("Reserved shortcut"); return; }
            m.key=e.chord;
            XwKeyboardMapping_FormatSource(m.source,sizeof m.source,m.key);
            assign(0);
            return;
        }
        return;
    }
    if(!p->connected) { fail("Press a button on player one first"); return; }
    int axis=-1;
    for(int i=0;i<6;i++) if(abs(p->gamepad_axes[i])>22000) axis=i;
    if(!m.armed) {
        m.armed=!p->gamepad_buttons && axis<0;
        return;
    }
    if(p->gamepad_pressed_buttons)
        m.pad=(AeronControllerDigitalSource){.kind=AERON_CONTROLLER_DIGITAL_BUTTON,
            .index=__builtin_ctz(p->gamepad_pressed_buttons),.threshold=.5f};
    else if(axis>=0) {
        for(int i=0;i<4;i++) if(pad()->mapping.axes[i].source==axis) {
            fail("Axis in use. Set it to None first."); return;
        }
        m.pad=(AeronControllerDigitalSource){.kind=p->gamepad_axes[axis]<0?
            AERON_CONTROLLER_DIGITAL_AXIS_NEGATIVE:AERON_CONTROLLER_DIGITAL_AXIS_POSITIVE,
            .index=axis,.threshold=.5f};
    } else return;
    pad_name(m.source,sizeof m.source,m.pad);
    assign(0);
}
static void change_axis(int i,int dir)
{
    XwControllerProfile *p=pad();
    XwInputAxisBinding *axes=p->mapping.axes;
    int next=axes[i].source;
    // Leave axes used by digital bindings alone. None is always available.
    for(;;) {
        next=wrap(next+1+dir,7)-1;
        if(next<0) break;
        size_t j=0;
        for(;j<p->binding_count;j++) {
            AeronControllerDigitalSource src=p->bindings[j].source;
            if(src.kind!=AERON_CONTROLLER_DIGITAL_BUTTON && src.index==next) break;
        }
        if(j==p->binding_count) break;
    }
    for(int j=0;j<4;j++) if(next>=0 && axes[j].source==next) axes[j].source=axes[i].source;
    axes[i].source=next;
}
static void change(int d,int activate)
{
    XwSettings *s=&m.draft;
    XwShellPreferences *g=&s->game.preferences;
    int r=id();
    if(r>=EFFECT && r<EFFECT+FX_COUNT) {
        if(m.modern) m.effects^=1u<<(r-EFFECT);
        return;
    }
    switch(r) {
    case ENGINE: {
        const char *next=editions_next(s->flight_version,d);
        // The flight clock is a separate preference shared across editions.
        if(strcmp(next,s->flight_version)) strcpy(s->flight_version,next);
        break;
    }
    case TIMING: s->flight_update_rate=!s->flight_update_rate; break;
    case FRONTEND:
        if(both_frontends()) strcpy(s->frontend_version,!strcmp(s->frontend_version,"xw98")?"xw94":"xw98");
        break;
    case INFLIGHT:
        if(both_frontends()) {
            const char *names[]={"frontend","xw94","xw98"};
            int i=!strcmp(s->inflight_frontend_version,"frontend")?0:!strcmp(s->inflight_frontend_version,"xw94")?1:2;
            strcpy(s->inflight_frontend_version,names[wrap(i+d,3)]);
        }
        break;
    case INTRO: s->skip_intro^=1; break;
    case TRANSITIONS: g->transitionsEnabled^=1; break;
    case SUBTITLES: g->spokenTextEnabled^=1; break;
    case CLASSIC: g->classicMissions^=1; break;
    case COLLISIONS: s->starfighter_collision_damage^=1; break;
    case INVULNERABLE: s->player_invulnerable^=1; break;
    case AMMO: s->unlimited_ammunition^=1; break;
    case LASERS: s->laser_convergence^=1; break;
    case RENDERER: m.modern^=1; m.renderer_edited=1; break;
    case RESOLUTION: m.output=(m.output+d+OUTPUT_COUNT)%OUTPUT_COUNT; break;
    case ASSET_FILTER:
        m.bilinear^=1;
        gl98_set_asset_filter(m.bilinear);
        break;
    case MIPMAPS:
        if(m.modern) m.mipmaps=wrap(m.mipmaps+d,GL98_MIP_COUNT);
        break;
    case BRIGHTNESS: g->brightness=clamp(g->brightness+d,0,8); break;
    case BACKDROPS: g->backdropsEnabled^=1; break;
    case STARS: g->highDetailStarfield^=1; break;
    case DEBRIS: g->debrisEnabled^=1; break;
    case GLOW: g->engineGlowEnabled^=1; break;
    case FIGHTERS: g->starfighterDetail=clamp(g->starfighterDetail+d,0,12); break;
    case SHIPS: g->starshipDetail=clamp(g->starshipDetail+d,0,12); break;
    case STATION: g->deathStarDetail=clamp(g->deathStarDetail+d,0,12); break;
    case MUSIC: if(dos_available()) g->musicEnabled^=1; break;
    case MUSIC_VOL: g->musicVolume=clamp(g->musicVolume+d,0,16); break;
    case SFX: g->sfxEnabled^=1; break;
    case SFX_VOL: g->sfxVolume=clamp(g->sfxVolume+d,0,16); break;
    case SPEECH: g->voiceEnabled^=1; break;
    case ENGINE_SFX: g->engineSoundEnabled^=1; break;
    case ENGINE_VOL: s->player_engine_sound_volume_percent=clamp(s->player_engine_sound_volume_percent+d*5,0,100); break;
    case FILTER: s->sb16_filter_enabled^=1; break;
    case MOUSE: s->mouse_flight^=1; break;
    case MOUSE_MODE: s->mouse_mode=!s->mouse_mode; break;
    case MOUSE_SPEED: s->mouse_sensitivity=clamp(s->mouse_sensitivity+d,1,9); break;
    case MOUSE_Y: s->mouse_invert_y^=1; break;
    case EXIT_GAME: if(activate) m.mode=QUIT; break;
    case DEFAULTS: if(activate) m.mode=RESET; break;
    default:
        if(r>=BIND && activate) { m.armed=0; m.mode=LISTEN; }
        else if(r>=DEADZONE && r<DEADZONE+3) {
            float *zone=&pad()->mapping.axes[r-DEADZONE].deadzone;
            *zone=clamp((int)(100*(*zone)+.5f)+d,0,95)*.01f;
        } else if(r>=INVERT && r<INVERT+4) pad()->mapping.axes[r-INVERT].invert^=1;
        else if(r>=AXIS && r<AXIS+4) change_axis(r-AXIS,d);
    }
}
static void page(int next)
{
    m.page=wrap(next,6);
    m.selected=m.first=0;
    rows();
    fprintf(stderr,"OpenXW: settings page %d\n",m.page);
}

static void discover(const AeronInputSnapshot *in)
{
    if(!in || !in->controllers[0].connected) return;
    XwControllerOptions *opt=&m.draft.controller;
    int model=XwControllerOptions_FindModel(opt,in->controllers[0].guid);
    if(model<0) {
        if(!XwControllerOptions_InitializeGamepads(opt,&m.draft.gamepad_defaults,in,m.error,sizeof m.error)) {
            fail(NULL);
            return;
        }
        model=XwControllerOptions_FindModel(opt,in->controllers[0].guid);
    }
    if(model!=m.model) { m.model=model; m.selected=m.first=0; m.changed=1; rows(); }
}
static void open_page(int initial, const AeronInputSnapshot *in)
{
    if(m.open) return;
    memset(&m,0,sizeof m);
    m.open=m.changed=1;
    m.draft=*XwConfig_Settings();
    m.modern=gl98_modern;
    m.output=saved_output();
    m.bilinear=menu_asset_filter();
    m.mipmaps=gl98_mipmaps;
    m.effects=fx_mask;
    m.model=-1;
    for(size_t j=0;j<m.draft.controller.count;j++)
        if(m.draft.controller.models[j].kind==AERON_CONTROLLER_KIND_GAMEPAD) { m.model=j; break; }
    discover(in);
    page(initial);
    fprintf(stderr,"OpenXW: settings open, page %d, flight %s\n",m.page,m.draft.flight_version);
    XwPort_SetSettingsOpen(1);
    XwInput_BeginCaptureFrame(in,true);
}
int menu_open(void) { return m.open; }
void menu_request(void) { open_page(XwPort_SettingsPage(),Aeron_InputSnapshot()); }

static int leave_menu(int quit)
{
    XwPort_SetSettingsOpen(0);
    m.open=0;
    return !quit;
}

static int close_menu(int quit)
{
    if(!quit && !gl98_resize(heights[m.output])) {
        m.output=saved_output();
        fail("Could not change resolution");
        rows();
        m.changed=1;
        return 1;
    }
    if((XwPreferences_HasPendingSave() && !XwPreferences_RetrySave(m.error,sizeof m.error)) ||
       !menu_apply(&m.draft,1,m.renderer_edited?m.modern:-1,m.error,sizeof m.error)) {
        fprintf(stderr,"OpenXW: settings not saved: %s\n",m.error);
        m.mode=quit ? EXIT_FAILED : SAVE_FAILED;
        m.changed=1;
        return 1;
    }
    gl98_mipmaps=m.mipmaps;
    fx_mask=m.effects;
    if(m.renderer_edited) gl98_set_modern(m.modern);
    XwPreferences_ApplyPending();
    fprintf(stderr,"OpenXW: settings saved, next flight %s, frontend %s\n",
            m.draft.flight_version,m.draft.frontend_version);
    return leave_menu(quit);
}

static int navigate(const AeronInputSnapshot *in)
{
    unsigned b=in->controllers[0].gamepad_buttons;
    int dir=(b&PAD(DPAD_UP))?-1:(b&PAD(DPAD_DOWN))?1:0;
    uint64_t now=Aeron_NowUs();
    if(dir!=m.held) { m.held=dir; m.repeat=now+350000; }
    else if(dir && now>=m.repeat) m.repeat=now+85000;
    else dir=0;
    if(in->key_typed[AERON_KEY_UP] || in->mouse.wheel_y>0) return -1;
    if(in->key_typed[AERON_KEY_DOWN] || in->mouse.wheel_y<0) return 1;
    if(KEY(PAGEUP)) return -PANEL_ROWS;
    if(KEY(PAGEDOWN)) return PANEL_ROWS;
    return dir;
}

int menu_input(const AeronInputSnapshot *in)
{
    const AeronMouseSnapshot *mouse=&in->mouse;
    unsigned b=in->controllers[0].gamepad_pressed_buttons;
    int back=KEY(F11) || KEY(ESCAPE) || (b&PAD(BACK)) || (mouse->pressed_buttons&AERON_MOUSE_BUTTON_RIGHT);
    int click=mouse->pressed_buttons&AERON_MOUSE_BUTTON_LEFT;
    int enter=KEY(RETURN) || KEY(KP_ENTER) || (b&PAD(SOUTH));
    if(!m.open) {
        static int consumed;
        if(!in->key_down[AERON_KEY_TAB] && !in->key_released[AERON_KEY_TAB]) consumed=0;
        int key=XwKeyboardMapping_Trigger(in,XW_KEYBOARD_SHORTCUT_RENDERER);
        if(!consumed && key>=0 && !XwInput_KeyBlocked(key) && XwInput_RendererShortcutAllowed()) {
            gl98_set_modern(!gl98_modern);
            consumed=1;
        }
        XwInput_SuppressRendererTab(consumed);
        // Keep Esc available to text entry, dialogs and the flight recorder.
        if(KEY(F11) || (b&PAD(BACK)) || (KEY(ESCAPE) && XwInput_SettingsShortcutAllowed()))
            open_page(PAGE_GAME,in);
        return 1;
    }
    discover(in);
    if(m.mode!=NORMAL) {
        int previous=m.mode;
        if(mouse->relative_x || mouse->relative_y) {
            m.x=mouse->raw_x;
            m.y=mouse->raw_y;
            m.cursor=1;
        }
        if(back || (m.mode!=LISTEN && (b&PAD(EAST)))) m.mode=NORMAL;
        else if(m.mode==LISTEN) listen(in);
        else if(enter || (click && mouse->raw_x>=36 && mouse->raw_x<604 && mouse->raw_y>=179 && mouse->raw_y<307)) {
            if(m.mode==QUIT) return close_menu(1);
            if(m.mode==EXIT_FAILED) return leave_menu(1);
            if(m.mode==SAVE_FAILED) {
                // Undo live previews. A failed resize must never trap the player.
                gl98_set_asset_filter(menu_asset_filter());
                gl98_resize(heights[saved_output()]);
                return leave_menu(0);
            }
            if(m.mode==CONFLICT) assign(1);
            if(m.mode==RESET) {
                if(m.page==PAGE_KEYS) m.draft.keyboard=XwConfig_DefaultSettings()->keyboard;
                else if(pad()) *pad()=m.draft.gamepad_defaults;
            }
            m.mode=NORMAL;
        }
        if(previous!=m.mode) { m.changed=1; rows(); }
        return 1;
    }
    if(back || (b&PAD(EAST))) return close_menu(0);
    int dir=navigate(in);
    int side=(KEY(RIGHT) || (b&PAD(DPAD_RIGHT))) - (KEY(LEFT) || (b&PAD(DPAD_LEFT)));
    int tab=(KEY(TAB) || (b&PAD(RIGHT_SHOULDER))) - !!(b&PAD(LEFT_SHOULDER));
    int clear=KEY(DELETE) || KEY(BACKSPACE) || (b&PAD(WEST));
    int moving=mouse->relative_x || mouse->relative_y;
    int action=dir || side || enter || click || tab || clear;
    if(!action && !moving) return 1;
    m.cursor=moving || click;
    int previous=m.selected;
    if(m.cursor) {
        m.x=mouse->raw_x; m.y=mouse->raw_y;
        if(click && m.y>=62 && m.y<95 && m.x>=20 && m.x<620) page((m.x-20)/100);
        else if(m.y>=108 && m.y<378 && m.x>=20 && m.x<614) {
            int row=m.first+(m.y-108)/27;
            if(row<m.count) {
                m.selected=row;
                if(click) { enter=1; side=m.x<320?-1:1; }
            }
        } else if(click && m.y>=450) return close_menu(0);
    }
    // Hover never changes the list of options or scrolls beyond its visible rows.
    if(!action) {
        if(previous!=m.selected) m.changed=1;
        return 1;
    }
    m.changed=1;
    if(tab) page(m.page+tab);
    if(dir) m.selected=wrap(m.selected+dir,m.count);
    if(clear && id()>=BIND) clear_action(id()-BIND);
    else if(enter && id()==CLOSE) return close_menu(0);
    else if(enter || side) change(side<0?-1:1,enter);
    rows();
    return 1;
}

int menu_draw(void)
{
    if(!m.changed) { panel_present(0,m.cursor,m.x,m.y); return 1; }
    Panel p={.page=m.page,.first=m.first,.selected=m.selected,.count=m.count};
    for(int i=0;i<PANEL_ROWS && i+p.first<m.count;i++) {
        Row *r=&m.rows[i+p.first];
        SET(p.rows[i].label,"%s",r->label);
        SET(p.rows[i].value,"%s",r->value);
    }
    SET(p.status,"%s %d   %02d / %02d",XwProfile_HasMission()?"Mission":"Flight",
        XwGameVersion_Year(XwProfile_MissionFlight()->version),p.selected+1,p.count);
    SET(p.footer,"Up/Down Move   Left/Right Change   Enter/A Set");
    SET(p.help,"Changes save when you close settings.");
    int r=id();
    if(r==ENGINE || r==TIMING || r==INFLIGHT || r==LASERS || r==CLASSIC)
        SET(p.help,"Applies at the next mission selection.");
    if(r==ENGINE && XwProfile_HasMission())
        SET(p.help,"Flying %d now. Next mission uses %d.",
            XwGameVersion_Year(XwProfile_MissionFlight()->version),next_year());
    if(r>=EFFECT && r<EFFECT+FX_COUNT)
        SET(p.help,"%s",m.modern?effects[r-EFFECT].help:"Choose Modern above to enable these effects.");
    if(r==MIPMAPS) SET(p.help,"1998 flight. Pinedra uses the system setting.");
    if(r==ASSET_FILTER) SET(p.help,"Smooth room and cockpit art. Settings stay sharp.");
    if(r==RESOLUTION) {
        if(heights[m.output]!=gl98_height)
            SET(p.help,"Active %dx%d. Apply on save and close.",gl98_width,gl98_height);
        else SET(p.help,"%s",m.modern?"Modern draws 3D at this size.":"Classic scales the original image to this size.");
    }
    if(r==RENDERER) {
        int active=XwGameVersion_Year(XwProfile_MissionFlight()->version);
        if(!m.modern && XwProfile_HasMission() && active!=next_year())
            SET(p.help,"Now %d: %s. Next %d: %s.",active,classic_size(active),
                next_year(),classic_size(next_year()));
        else SET(p.help,"Saves on close. Tab in flight toggles temporarily.");
    }
    if((r>=INVERT && r<INVERT+4) || r==MOUSE_Y)
        SET(p.help,"Flight only. Menu cursor direction stays normal.");
    if(r==FRONTEND || r==INTRO) SET(p.help,"Applies when you next launch OpenXW.");
    if(r==ENGINE && !strcmp(m.draft.flight_version,editions_next(m.draft.flight_version,1)))
        SET(p.help,"Install another edition to switch engines.");
    if((r==INFLIGHT || r==FRONTEND) && !both_frontends())
        SET(p.help,"Switching menus needs DOS and Windows data.");
    if(r==MUSIC || r==MUSIC_VOL) SET(p.help,"%s",editions_has_cd()?"Adaptive music uses the 1994 CD AdLib files.":
        dos_available()?"Adaptive music uses the 1993 AdLib files.":"AdLib requires 1993 or 1994 game data.");
    if(m.page==PAGE_PAD && r>=AXIS && r<INVERT)
        SET(p.help,"Assigned stick axes swap. Bound triggers skip.");
    if(m.page==PAGE_PAD && r<0) SET(p.help,"Press a button on your MiSTer gamepad.");
    if(r>=BIND) {
        SET(p.help,"%s / %s",XwInputActions_CategoryName(XwInputActions_Category(r-BIND)),
            m.rows[m.selected].label);
        SET(p.footer,"Enter/A Bind   Del/X Clear   PgUp/Dn Scroll");
    }
    SET(p.hint,"Enter/A Confirm     Esc/Select Cancel");
    switch(m.mode) {
    case LISTEN:
        SET(p.prompt,"%s",m.rows[m.selected].label);
        SET(p.detail,"%s",m.page==PAGE_PAD?"Press a button or move a free axis":"Press a key or shortcut");
        SET(p.hint,"Esc or Select to cancel");
        break;
    case CONFLICT:
        SET(p.prompt,"Move %s from this action?",m.source);
        SET(p.detail,"%s",XwInputActions_DisplayName(m.previous));
        break;
    case RESET:
        SET(p.prompt,"Restore default controls?");
        SET(p.detail,"Replaces this page of bindings.");
        break;
    case QUIT:
        SET(p.prompt,"Save settings and exit OpenXW?");
        SET(p.detail,"Current flight progress will be lost.");
        break;
    case SAVE_FAILED:
    case EXIT_FAILED:
        SET(p.prompt,"Could not save settings");
        SET(p.detail,"%s",m.mode==EXIT_FAILED ? "Exit without saving?" : "Discard changes and return to the game?");
        SET(p.hint,"Enter/A Yes     Esc/Select Keep editing");
        break;
    case ERROR_BOX:
        SET(p.prompt,"Settings");
        SET(p.detail,"%s",m.error);
        SET(p.hint,"Enter/A to return");
        break;
    }
    panel_paint(&p);
    panel_present(1,m.cursor,m.x,m.y);
    m.changed=0;
    return 1;
}
