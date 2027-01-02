// Link this against the ARM engine with simulated SDL inputs. No GPU access.
#include "input.h"
#include "config.h"
#include "title.h"
#include <assert.h>
extern float framelag, MoveAccell, MaxMoveSpeed, TurnAccell, MaxTurnSpeed;
extern float RollAccell, MaxRollSpeed, NitroFuel;
extern MENU *CurrentMenu;
static Uint8 keys[512];
static Sint16 axes[4];
static unsigned mask;
static Uint8 hat;
Uint8 __wrap_SDL_JoystickGetHat(SDL_Joystick *j,int h) { return hat; }
static SHIPCONTROL state;
const Uint8 *__wrap_SDL_GetKeyboardState(int *n) { if(n)*n=512; return keys; }
SDL_Keycode __wrap_SDL_GetKeyFromScancode(SDL_Scancode k) { return 'a'+k-SDL_SCANCODE_A; }
SDL_bool __wrap_SDL_JoystickGetAttached(SDL_Joystick *j) { return SDL_TRUE; }
Uint8 __wrap_SDL_JoystickGetButton(SDL_Joystick *j,int b) {return (mask>>b)&1;}
Sint16 __wrap_SDL_JoystickGetAxis(SDL_Joystick *j,int a) { return axes[a]; }
static void step(void) { ReadInput(); control_ship(&default_config,&state); }
int __wrap_main(void) {
    framelag=MoveAccell=MaxMoveSpeed=TurnAccell=MaxTurnSpeed=RollAccell=MaxRollSpeed=1;
    NitroFuel=0; CurrentMenu=NULL;
    JoystickInfo[0].sdl_joy=(SDL_Joystick*)axes;
    step();
    axes[0]=2800; axes[1]=-2400; step();
    assert(!state.forward && !state.right);
    axes[0]=0; axes[1]=-32768; step();
    assert(state.forward>.99 && !state.pitch && !state.yaw);
    axes[1]=0; axes[0]=32767; step(); assert(state.right>.99 && !state.yaw);
    axes[0]=0; axes[2]=16384; axes[3]=-16384; step();
    assert(state.yaw>0 && state.pitch>0 && !state.forward && !state.right);
    assert(default_config.move_sensitivity==100 && default_config.aim_sensitivity==100);
    axes[0]=16384;
    step();
    float move=state.right, aim=state.yaw;
    default_config.move_sensitivity=50;
    step(); assert(state.right>0 && state.right<move && state.yaw==aim);
    default_config.move_sensitivity=200;
    step(); assert(state.right>move && state.yaw==aim);
    default_config.move_sensitivity=100;
    default_config.aim_sensitivity=50;
    step(); assert(state.right==move && state.yaw>0 && state.yaw<aim);
    default_config.aim_sensitivity=200;
    step(); assert(state.right==move && state.yaw>aim);
    axes[0]=axes[2]=32767; axes[3]=0;
    default_config.move_sensitivity=default_config.aim_sensitivity=50;
    step(); assert(state.right>.99f && state.yaw>.99f);
    default_config.move_sensitivity=default_config.aim_sensitivity=100;
    puts("PASS: independent stick response and full travel");
    axes[0]=axes[2]=16384; axes[1]=axes[3]=-16384;
    default_config.invert_pitch=default_config.invert_turn=1;
    for (int bits=0;bits<16;bits++) {
        default_config.invert_lx=!!(bits&1);
        default_config.invert_ly=!!(bits&2);
        default_config.invert_rx=!!(bits&4);
        default_config.invert_ry=!!(bits&8);
        step();
        assert(state.right*((bits&1)?-1:1)>0);
        assert(state.forward*((bits&2)?-1:1)>0);
        assert(state.yaw*((bits&4)?-1:1)>0);
        assert(state.pitch*((bits&8)?-1:1)>0);
    }
    default_config.invert_pitch=default_config.invert_turn=0;
    default_config.invert_lx=default_config.invert_ly=0;
    default_config.invert_rx=default_config.invert_ry=0;
    puts("PASS: all 16 inversion combinations independent of mouse");
    axes[0]=axes[1]=axes[2]=axes[3]=0;
    mask=(1<<9)|(1<<5); step(); assert(state.fire_primary && !state.fire_secondary && state.up>0);
    mask=(1<<8)|(1<<4); step(); assert(state.fire_secondary && !state.fire_primary && state.up<0);
    mask=1; step(); assert(state.fire_primary && !state.fire_secondary && !state.roll);
    mask=2; step(); assert(!state.fire_primary && state.fire_secondary && !state.roll);
    mask=0; hat=SDL_HAT_LEFT; step(); assert(state.roll>0 && !state.fire_primary);
    hat=SDL_HAT_RIGHT; step(); assert(state.roll<0 && !state.fire_secondary);
    hat=0;
    mask=1<<2; step(); assert(state.select_next_primary && !state.turbo);
    step(); assert(!state.select_next_primary);
    mask=0; step(); assert(AnyKeyReleased());
    keys[SDL_SCANCODE_W]=keys[SDL_SCANCODE_A]=1; step();
    assert(state.forward>0 && state.right<0);
    keys[SDL_SCANCODE_W]=keys[SDL_SCANCODE_A]=0;
    keys[SDL_SCANCODE_S]=keys[SDL_SCANCODE_D]=1; step();
    assert(state.forward<0 && state.right>0 && !state.turbo);
    if (SDL_Init(0) != 0) return 3;
    if (getenv("PX_TEST_PILOT")) {
        assert(read_config(&default_config,getenv("PX_TEST_PILOT")));
        assert(default_config.move_forward.key[0]==SDLK_w);
        assert(default_config.move_backward.key[0]==SDLK_s);
        assert(default_config.move_up.key[0]==SDLK_SPACE);
        assert(default_config.move_down.key[0]==128+SDL_SCANCODE_LCTRL);
        assert(default_config.turbo.key[0]==128+SDL_SCANCODE_LSHIFT);
        assert(default_config.move_sensitivity==100 && default_config.aim_sensitivity==100);
        extern MENU MENU_NEW_Controls;
        extern USERCONFIG Config;
        Config=default_config;
        MENU *settings=MENU_NEW_Controls.Item[2].Value;
        settings->FuncEntry(settings);
        SLIDER *left=settings->Item[1].Variable, *right=settings->Item[2].Variable;
        assert(left->value==100 && right->value==100);
        left->value=70; right->value=140;
        settings->FuncExit(settings);
        default_config=Config;
        assert(default_config.move_sensitivity==70 && default_config.aim_sensitivity==140);
        MENU *pause=MENU_InGameSingle.Item[1].Value;
        assert(pause->Item[0].Variable==left && pause->Item[1].Variable==right);
        default_config.invert_lx=default_config.invert_ry=1;
        default_config.invert_ly=default_config.invert_rx=0;
        assert(write_config(&default_config,"px-axis-roundtrip.txt"));
        default_config.invert_lx=default_config.invert_ry=0;
        assert(read_config(&default_config,"px-axis-roundtrip.txt"));
        assert(default_config.move_sensitivity==70 && default_config.aim_sensitivity==140);
        puts("PASS: stick menus, old pilot defaults and saved sensitivity");
        assert(default_config.invert_lx && !default_config.invert_ly);
        assert(!default_config.invert_rx && default_config.invert_ry);
        assert(default_config.move_forward.key[0]==SDLK_w);
        puts("PASS: migrated pilot bindings and saved axes");
    }
    puts("PASS: sticks, drift, aim, triggers, vertical thrust, weapon cycle, respawn release, WASD");
    return 0;
}
