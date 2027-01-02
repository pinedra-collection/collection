// The emulated driver records real Pinedra commands for offline model replay.
#include "gl_int.h"
#include "gl98.h"
#include "hud.h"
#include "xw_dos94/render/display.h"
#include "menu.h"
#include "xw_runtime/runtime/flight_sim.h"
#include "xw/flight/replay/replay.h"
#include <stdio.h>
#include <stdlib.h>

static pnd_dev *device;

int capture_init(void)
{
    device = dev_open(1, 0);
    if (!device) return 0;
    pnd_gl_config config = {
        .width = gl98_width, .height = gl98_height, .framebuffers = 2,
        .fast = 1, .discard_on_swap = 1, .vp_scale = {1, 1},
        .capture_dir = getenv("XW_CAPTURE_DIR"), .capture_frame = UINT32_MAX
    };
    pnd_gl_create(device, &config);
    return 1;
}

int capture_resize(int width, int height)
{
    fb_resize(width,height);
    return g->win_w==width && g->win_h==height;
}

int capture_present(unsigned triangles, int indexed)
{
    static unsigned draws;
    static int saw_replay;
    if (g_replayviewmode) saw_replay = 1;
    const char *limit = getenv("XW_FRAME");
    unsigned frame = limit ? (unsigned)atoi(limit) : 10;
    int training = getenv("XW_TRAIN") != NULL;
    int done = (!training || triangles || indexed) && ++draws >= frame;
    if (getenv("XW_MENU_TEST")) done=test_menu_done();
    if (indexed && training) fprintf(stderr, "VGA frame %u\n", draws);
    if (triangles) fprintf(stderr, "Flight frame %u: %u DX5 triangles\n", draws, triangles);
    if (done) g->cfg.capture_frame = g->frame;
    pnd_gl_swap();
    const pnd_gl_stats *s = pnd_gl_get_stats();
    // A complete throttle-to-zero run takes longer than 600 frames.
    unsigned limit_frame=getenv("XW_THROTTLE_TEST") ? 1000 : 600;
    if (done || s->frame > limit_frame) {
        dos_visibility_report();
        if (getenv("XW_DOS_READBACK")) {
            if (!Dos94_display || !gl98_modern || !indexed) return -1;
            dos_hd_classic();
            char path[1024];
            snprintf(path,sizeof path,"%s/vga.bin",getenv("XW_CAPTURE_DIR"));
            FILE *out=fopen(path,"wb");
            if (!out || fwrite(Dos94_display->published,1,DOS94_SCREEN_BYTES,out)!=DOS94_SCREEN_BYTES ||
                fclose(out)) return -1;
        }
        fprintf(stderr, "Menus: %u room uploads in %u draws, %u panel uploads, %u pointer uploads\n",
                gl98_room_uploads, gl98_room_draws, gl98_panel_uploads, gl98_pointer_uploads);
        fprintf(stderr, "Starfield: %u points\n", gl98_stars);
        fprintf(stderr, "Cockpit: %u uploads in %u frames, %u speed glyphs\n", gl98_updates, gl98_cockpits, hud_speed_glyphs);
        fprintf(stderr, "Frame %u: unsupported=%llu dropped=%llu overflow=%u\n", s->frame,
                (unsigned long long)s->unsupported, (unsigned long long)s->vtx_dropped, s->bin_overflow);
        if (getenv("XW_REPLAY_TEST")) {
            if (!saw_replay || !XwFlightSim_IsPlayerControl() || XwFlightSim_IsPaused()) {
                fprintf(stderr, "Replay test failed to return control to the pilot\n");
                return -1;
            }
            fprintf(stderr, "Replay test returned to live flight\n");
        }
        if (getenv("XW_THROTTLE_TEST") && hud_speed_glyphs <= 3) {
            fprintf(stderr, "Throttle test did not update the speed display\n");
            return -1;
        }
        return done && !s->unsupported && !s->vtx_dropped && !s->bin_overflow ? 0 : -1;
    }
    return 1;
}

void capture_shutdown(void)
{
    pnd_gl_destroy();
    dev_close(device);
}
