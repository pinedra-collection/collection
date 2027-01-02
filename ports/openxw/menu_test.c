// Capture-only integration tests. Use the same snapshots as the SDL adapter.
#include "menu.h"
#include "gl98.h"
#include "effects.h"
#include "xw_runtime/runtime/flight_sim.h"
#include "xw_runtime/input/input_bridge.h"
#include "xw_runtime/input/controller_mapping.h"
#include "xw_runtime/config/config.h"
#include "xw_runtime/storage/file_io.h"
#include "xw_runtime/storage/storage.h"
#include "xw/frontend/register.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tick, stage, live, done;
static void key(AeronInputSnapshot *in, int k)
{
    in->key_pressed[k]=in->key_released[k]=in->key_typed[k]=1;
    in->key_events[in->key_event_count++]=(AeronKeyEvent){{k,0},1,0};
    in->key_events[in->key_event_count++]=(AeronKeyEvent){{k,0},0,0};
}
static void check(int ok,const char *reason)
{
    if(!ok) { fprintf(stderr,"Settings test failed: %s\n",reason); exit(2); }
}
void test_menu_input(AeronInputSnapshot *in)
{
    static int initialized;
    if(!initialized && getenv("XW_ASSET_FILTER"))
        gl98_set_asset_filter(atoi(getenv("XW_ASSET_FILTER")));
    if(!initialized && getenv("XW_FX_TEST")) {
        fx_mask=atoi(getenv("XW_FX_TEST"));
    }
    initialized=1;
    const char *test=getenv("XW_MENU_TEST");
    if(!test) return;
    AeronControllerSnapshot *p=in->controllers;
    *p=(AeronControllerSnapshot){.connected=1,.kind=AERON_CONTROLLER_KIND_GAMEPAD,.instance_id=1,
        .gamepad_available_buttons=32767,.gamepad_available_axes=63,
        .name="Test gamepad",.guid="0123456789abcdef0123456789abcdef"};
    if(!strcmp(test,"filter") || !strcmp(test,"nearest")) {
        // Start with both room and cursor resident. Save Off, reopen the
        // menu and save again. Both captures end on the same room tick.
        if(!tick && !gl98_pointer_uploads) return;
        ++tick;
        int restore=!strcmp(test,"filter");
        if(tick==2 || tick==14) key(in,AERON_KEY_F11);
        if(tick==4 || tick==16) key(in,AERON_KEY_TAB);
        if(tick==6 || tick==7 || tick==18 || tick==19) key(in,AERON_KEY_DOWN);
        if(tick==8 || (restore && tick==20)) key(in,AERON_KEY_RIGHT);
        if(tick==10 || tick==22) key(in,AERON_KEY_ESCAPE);
        if(tick==12 || tick==24) {
            int expected=tick==24 && restore;
            check(!menu_open(),"filter menu still open");
            check(AeronConfigFile_GetBool(XwConfig_UserDocument(),XW_ASSET_FILTER_KEY,!expected)==expected,
                  "asset filter preference lost");
            check(gl98_pointer_uploads==1,"filter replaced the cursor texture");
        }
        if(tick==100) done=1;
        return;
    }
    if(!strcmp(test,"pilot")) {
        if(done || !gl98_pointer_uploads) return;
        // The capture runner binds a new, disposable user directory.
        const char *path="CHECK.PLT";
        REGISTER_PilotFileRecord old={0}, next={0}, loaded;
        next.score=100;
        check(XwStorage_WriteAtomic(path,&old,sizeof old),"seed pilot");
        AeronFile *f=XwStorage_Open(path,"wb");
        check(f && XwFile_Write(&next,1,16,f)==16,"start short save");
        check(!XwStorage_Open(path,"wb"),"overlapping write");
        check(XwStorage_CloseGlobalStream(f,1)!=0,"accepted short pilot");
        f=XwStorage_Open(path,"rb");
        check(f && XwFile_Read(&loaded,sizeof loaded,1,f)==1 && !XwFile_Close(f) &&
              !memcmp(&old,&loaded,sizeof old),"lost old pilot");
        f=XwStorage_OpenRoot(AERON_VFS_ROOT_USER,path,"wb");
        check(f && XwFile_Write(&next,sizeof next,1,f)==1 && !XwFile_Close(f),"save pilot");
        f=XwStorage_Open(path,"rb");
        check(f && XwFile_Read(&loaded,sizeof loaded,1,f)==1 && !XwFile_Close(f) &&
              !memcmp(&next,&loaded,sizeof next),"new pilot missing");
        check(!XwStorage_Open("CHECK.PLT.tmp","rb"),"stale pilot temp");
        done=1;
        return;
    }
    if(!strcmp(test,"savefail")) {
        // With XW_USER mounted read-only, exercise both escape routes.
        if(!tick && !gl98_pointer_uploads) return;
        ++tick;
        if(tick==2 || tick==14) key(in,AERON_KEY_F11);
        if(tick==4) key(in,AERON_KEY_TAB);
        if(tick==6 || (tick>=16 && tick<=21)) key(in,AERON_KEY_DOWN);
        if(tick==7) key(in,AERON_KEY_LEFT);
        if(tick==8) key(in,AERON_KEY_ESCAPE);
        if(tick==10 || tick==23 || tick==25) {
            check(menu_open(),"expected a confirmation");
            key(in,AERON_KEY_RETURN);
        }
        if(tick==12) check(!menu_open() && gl98_height==720,"could not discard changes");
        if(tick==27) {
            check(menu_open(),"missing exit warning");
            key(in,AERON_KEY_RETURN);
            check(!menu_input(in) && !menu_open(),"could not exit without saving");
            memset(in,0,sizeof *in);
            done=1;
        }
        return;
    }
    if(!strcmp(test,"roomsize")) {
        if(!tick && !gl98_pointer_uploads) return;
        ++tick;
        if(tick==2) key(in,AERON_KEY_F11);
        if(tick==4) key(in,AERON_KEY_TAB);
        if(tick==6) key(in,AERON_KEY_DOWN);
        if(tick==8) key(in,AERON_KEY_LEFT);
        if(tick==10) key(in,AERON_KEY_ESCAPE);
        if(tick==21) {
            check(!menu_open() && gl98_height==600,"room size not applied");
            check(gl98_pointer_uploads==1,"room cursor lost during resize");
            done=1;
        }
        return;
    }
    if(!strcmp(test,"pointer")) {
        // Wait until the room cursor is visible. Move for 24 frames in the
        // room, then 48 frames over two rows, then click the Video tab.
        static unsigned rooms, cursors, warmup, uploads, moves;
        // Hold still for a second of simulated time, then move every tick.
        // Animation uploads may run much slower than cursor updates.
        if(!tick && !gl98_pointer_uploads) return;
        ++tick;
        if(tick==1) {
            if (!warmup) uploads=gl98_room_uploads;
            if (++warmup<=60) { tick=0; return; }
            fprintf(stderr, "Idle room: %u uploads in 60 ticks\n", gl98_room_uploads-uploads);
            cursors=gl98_pointer_uploads;
            moves=gl98_cursor_moves;
        }
        if(tick==25) {
            fprintf(stderr, "Room cursor: %u moves in 24 ticks\n", gl98_cursor_moves-moves);
            check(gl98_cursor_moves-moves==24,"room cursor did not follow each input tick");
            check(gl98_pointer_uploads==cursors,"room pointer uploaded again");
            check(gl98_room_uploads<gl98_room_draws,"unchanged room uploaded again");
            rooms=gl98_room_draws;
            key(in,AERON_KEY_F11);
            return;
        }
        if(tick>=26) {
            check(menu_open(),"settings did not open");
            check(gl98_room_draws==rooms,"hidden room redrawn");
            unsigned expected=tick<=50 ? 1 : tick<=74 ? 2 : 3;
            check(gl98_panel_uploads==expected,"incorrect settings upload count");
            if(tick>=27) check(gl98_pointer_uploads==cursors+1,"settings pointer cache failed");
        }
        int x=tick<74 ? 30+tick*7 : 156;
        int y=tick<25 ? 280 : tick<50 ? 120 : tick<74 ? 147 : 78;
        in->mouse.relative_x=x-in->mouse.raw_x;
        in->mouse.relative_y=y-in->mouse.raw_y;
        in->mouse.raw_x=x;
        in->mouse.raw_y=y;
        if(tick==74) in->mouse.pressed_buttons=AERON_MOUSE_BUTTON_LEFT;
        if(tick==75) done=1;
        return;
    }
    if(!strcmp(test,"shortcuts")) {
        // Exercise the frontend where Start used to duplicate Select.
        if(!tick && !XwInput_SettingsShortcutAllowed()) return;
        ++tick;
        if(tick==3 || tick==9) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_START;
        if(tick==5) check(!menu_open(),"Start opened settings");
        if(tick==6 || tick==12 || tick==16) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_BACK;
        if(tick==8) check(menu_open(),"Select did not open settings");
        if(tick==11) check(menu_open(),"Start closed settings");
        if(tick==14) check(!menu_open(),"Select did not close settings");
        if(tick==18) {
            check(menu_open(),"Select did not reopen settings");
            done=1;
        }
        return;
    }
    if(!menu_open() && !XwFlightSim_IsPlayerControl()) return;
    if(++tick>440) check(0,"timeout");
    if(!strcmp(test,"lasers")) {
        if(tick==1) fx_mask=1u<<FX_LASERS;
        if(tick>=6) p->gamepad_buttons=1u<<AERON_GAMEPAD_BUTTON_SOUTH;
        if(tick==6) p->gamepad_pressed_buttons=p->gamepad_buttons;
        if(tick==9) {
            check(fx_lasers_drawn>0,"no visible laser drawn");
            done=1;
        }
        return;
    }
    if(!strcmp(test,"effects") || !strcmp(test,"effectsmenu")) {
        if(tick==1) {
            check(gl98_modern && fx_mask==(1u<<FX_COUNT)-1,"fresh Modern defaults missing");
            check(gl98_mipmaps==GL98_MIP_FAST,"Fast mipmaps not default");
        }
        if(tick==5 || tick==38) key(in,AERON_KEY_ESCAPE);
        if(tick==6) key(in,AERON_KEY_TAB);
        if(tick==7 || tick==8) key(in,AERON_KEY_DOWN); // Skip output and filter.
        if(tick>=9 && tick<=35 && tick%2) {
            key(in,tick%4==1?AERON_KEY_DOWN:AERON_KEY_RIGHT);
        }
        if(tick==36) key(in,AERON_KEY_DOWN);
        if(tick==37 && stage && !strcmp(test,"effectsmenu")) done=1;
        else if(tick==37 && stage) key(in,AERON_KEY_RIGHT);
        if(tick==41 && !stage) {
            check(!menu_open() && !fx_mask,"effects not disabled");
            menu_load_effects();
            check(!fx_mask,"disabled effects not saved");
            stage=1;
            tick=4; // Repeat the same menu inputs to restore every effect.
            return;
        }
        if(tick==41) {
            check(!menu_open() && fx_mask==(1u<<FX_COUNT)-1,"effects not enabled");
            check(gl98_mipmaps==GL98_MIP_SMOOTH,"mipmap selection not applied");
            gl98_mipmaps=GL98_MIP_PINEDRA;
            fx_mask=0;
            menu_load_effects();
            check(gl98_mipmaps==GL98_MIP_SMOOTH,"mipmap selection not saved");
            check(fx_mask==(1u<<FX_COUNT)-1,"effects not saved");
            key(in,AERON_KEY_TAB);
        }
        if(tick==47) {
            for(int i=0;i<FX_COUNT;i++) check(!fx_enabled(i),"Classic leaked a Modern effect");
            key(in,AERON_KEY_TAB);
        }
        if(tick==53) {
            for(int i=0;i<FX_COUNT;i++) check(fx_enabled(i),"Modern effect lost after Tab");
            // Optional isolated effect capture from the same chase camera.
            if(getenv("XW_CHASE_FX")) fx_mask=atoi(getenv("XW_CHASE_FX"));
            key(in,AERON_KEY_F1+2);
        }
        if(tick>=56 && tick<=86) {
            p->gamepad_buttons=1u<<AERON_GAMEPAD_BUTTON_SOUTH;
            if(tick==56) p->gamepad_pressed_buttons=p->gamepad_buttons;
        }
        if(tick==84) done=1;
        return;
    }
    if(!strcmp(test,"axes")) {
        // Move the virtual menu mouse down, invert pitch on Pad, repeat.
        static int original;
        p->gamepad_axes[AERON_GAMEPAD_AXIS_LEFTY]=24000;
        if(tick==5 || tick==30) {
            int cursor=XwControllerMapping_MenuAxis(XW_INPUT_AXIS_PITCH);
            int flight=XwControllerMapping_Axis(XW_INPUT_AXIS_PITCH);
            fprintf(stderr,"Pitch test: menu %d flight %d\n",cursor,flight);
            check(cursor>0 && abs(flight)==cursor,"menu cursor followed pitch inversion");
            if(tick==5) {
                original=flight;
                key(in,AERON_KEY_ESCAPE);
            } else {
                check(flight==-original,"flight pitch did not invert");
                done=1;
            }
        }
        if(tick==7 || tick==9 || tick==11) key(in,AERON_KEY_TAB);
        if(tick>=13 && tick<=21 && tick%2) key(in,AERON_KEY_DOWN);
        if(tick==23) key(in,AERON_KEY_RIGHT);
        if(tick==25) key(in,AERON_KEY_ESCAPE);
        return;
    }
    if(!strcmp(test,"resolution")) {
        // Save one step at a time, including the wrap from 1080 to 480.
        // Leave enough ticks between changes to use both DirectDraw buffers.
        static const int heights[]={720,960,1080,480,540,600,720,540};
        int pass=(tick-1)/26, step=(tick-1)%26;
        check(pass<7,"resolution timeout");
        if(step==4 || step==14) key(in,AERON_KEY_ESCAPE);
        if(step==6) key(in,AERON_KEY_TAB);
        // Change renderer and output together, then resize in Classic.
        if(step==7 && (pass==2 || pass==4)) key(in,AERON_KEY_RIGHT);
        if(step==8) key(in,AERON_KEY_DOWN);
        if(step==10) key(in,pass==6?AERON_KEY_LEFT:AERON_KEY_RIGHT);
        if(step==12 && pass==6) key(in,AERON_KEY_LEFT);
        if(step==14) check(menu_open() && gl98_height==heights[pass],"resized before save");
        if(step==24) {
            int h=heights[pass+1];
            check(!menu_open() && gl98_height==h && gl98_width==h*4/3,"live output size incorrect");
            check(AeronConfigFile_GetInt(XwConfig_UserDocument(),XW_HEIGHT_KEY,0)==h,"resolution not saved");
            check(gl98_modern==(pass<2 || pass>=4),"wrong renderer after resize");
            check(XwFlightSim_IsPlayerControl(),"flight lost after resize");
            if(pass==6) done=1;
        }
        return;
    }
    if(!strcmp(test,"renderer")) {
        if(tick==5 || tick==11 || tick==20 || tick==26) key(in,AERON_KEY_ESCAPE);
        if(tick==7) key(in,AERON_KEY_TAB);
        if(tick==9) key(in,AERON_KEY_RIGHT);
        if(tick==15) {
            check(!gl98_modern && !menu_open(),"Video renderer failed");
            check(!AeronConfigFile_GetBool(XwConfig_UserDocument(),XW_MODERN_KEY,1),"Classic not saved");
            key(in,AERON_KEY_TAB);
        }
        if(tick==18) check(gl98_modern,"temporary toggle failed");
        if(tick==22) key(in,AERON_KEY_TAB);
        if(tick==31) {
            check(gl98_modern && !menu_open(),"unrelated save lost live renderer");
            check(!AeronConfigFile_GetBool(XwConfig_UserDocument(),XW_MODERN_KEY,1),"Tab changed preference");
            done=1;
        }
        return;
    }
    if(!strcmp(test,"toggle") || !strcmp(test,"classic")) {
        if(tick==5 || tick==18) key(in,AERON_KEY_TAB);
        if(tick==15) {
            check(!gl98_modern && !menu_open(),"Tab did not select Classic");
            if(!strcmp(test,"classic")) done=1;
        }
        if(tick==30) {
            check(gl98_modern && !menu_open(),"Tab did not restore Modern");
            done=1;
        }
        return;
    }
    if(!strcmp(test,"timing")) {
        // An explicit Native preference survives switching and reopening.
        if(tick==2 || tick==14) key(in,AERON_KEY_F11);
        if(tick==4 || tick==16) key(in,AERON_KEY_DOWN);
        if(tick==6 || tick==10 || tick==18) key(in,AERON_KEY_RIGHT);
        if(tick==8) key(in,AERON_KEY_UP);
        if(tick==12 || tick==20) key(in,AERON_KEY_ESCAPE);
        if(tick==13 || tick==21) {
            check(!menu_open(),"could not save timing");
            check(!strcmp(XwConfig_Settings()->flight_version,"xw93"),"expected floppy edition");
            check(XwConfig_Settings()->flight_update_rate==(tick==13 ? XW_FLIGHT_UPDATE_RATE_NATIVE :
                  XW_FLIGHT_UPDATE_RATE_UNLOCKED),"flight timing preference lost");
            check(XwProfile_ActiveFlightRate()==XW_FLIGHT_UPDATE_RATE_UNLOCKED,"active flight clock changed");
            if(tick==21) done=1;
        }
        return;
    }
    if(!strcmp(test,"switch")) {
        if(!menu_open()) live++;
        const char *order=getenv("XW_EXPECT_FLIGHTS");
        check(order && strlen(order)>=4 && stage*2+1<strlen(order),"missing expected flight order");
        const char *year=order+2*stage;
        int expected=10*(year[0]-'0')+(year[1]-'0');
        if(live==5 && !menu_open()) {
            int active=XwGameVersion_Year(XwProfile_ActiveFlight()->version);
            fprintf(stderr,"Settings test: flying %d\n",active);
            check(active==1900+expected,"wrong flight engine");
            check(XwProfile_ActiveFlightRate()==XW_FLIGHT_UPDATE_RATE_UNLOCKED,"switch reset flight timing");
            if(!year[2]) { done=1; return; }
            key(in,AERON_KEY_ESCAPE);
        } else if(live==6 && !menu_open()) {
            check(!strncmp(XwConfig_Settings()->flight_version+2,year+2,2),"unsaved selection");
            check(XwGameVersion_Year(XwProfile_ActiveFlight()->version)==1900+expected,"current mission changed");
        } else if(live==7) {
            // Exercise both render paths while a different edition is pending.
            key(in,AERON_KEY_TAB);
        } else if(live==14) {
            check(!gl98_modern,"Classic failed during edition switch");
            check(XwGameVersion_Year(XwProfile_ActiveFlight()->version)==1900+expected,"renderer changed edition");
            key(in,AERON_KEY_TAB);
        } else if(live==22) {
            check(gl98_modern,"Modern failed during edition switch");
            key(in,AERON_KEY_A+7);  // H leaves the Proving Grounds.
            stage++;
            live=0;
        }
        if(menu_open()) {
            static int edit;
            key(in,edit?AERON_KEY_ESCAPE:AERON_KEY_RIGHT);
            edit=!edit;
        }
        return;
    }
    if(tick==5) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_BACK;
    if(tick==7) {
        check(menu_open(),"Select did not open settings");
        if(!strcmp(test,"settings")) { done=1; return; }
    }
    if(tick==8 || tick==10 || tick==12) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_RIGHT_SHOULDER;
    if(tick==14) key(in,AERON_KEY_PAGEDOWN);
    if(tick>=16 && tick<=22 && !(tick%2)) key(in,AERON_KEY_DOWN);
    if(tick==23 && !strcmp(test,"pad")) done=1;
    if(tick==24 || tick==28 || tick==30) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_SOUTH;
    if(tick==32) key(in,AERON_KEY_ESCAPE);
    if(tick==38) {
        check(!menu_open(),"failed to close");
        const XwControllerProfile *map=&XwConfig_Settings()->controller.models[0].profile;
        int found=0;
        for(int i=0;i<map->binding_count;i++)
            if(map->bindings[i].source.kind==AERON_CONTROLLER_DIGITAL_BUTTON &&
               map->bindings[i].source.index==AERON_GAMEPAD_BUTTON_SOUTH)
                found=map->bindings[i].action==XW_INPUT_ACTION_CYCLE_WEAPON_GROUP;
        check(found,"pad binding missing");
        done=1;
    }
}
void test_menu_frame(int ui)
{
    const char *test=getenv("XW_MENU_TEST");
    if (test && !strcmp(test,"pointer")) {
        if ((tick>=1 && tick<=24) || (tick>=26 && tick<=74)) check(ui==GL98_UI_CHANGED,"cursor movement skipped");
        if (tick==75) check(ui==GL98_UI_IDLE,"idle settings submitted again");
    }
}
int test_menu_done(void) { return done; }
