#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "io.h"
#include "xw_runtime/runtime/flight_loading.h"
#ifdef XW_GL98
#include "gl98.h"
#include "hud.h"
#ifdef XW_AUDIO_PROFILE
#include "audio_profile.h"
#endif
#include "menu.h"
#else
#define XW_EDITION XW_GAME_VERSION_94
#endif
#include <stdio.h>
#include <aeron/dialog.h>
#include "xw_app/installation.h"
#include "xw_runtime/config/config.h"
#include "xw_runtime/runtime/port.h"
#include "xw_runtime/runtime/presentation.h"
#include "xw_runtime/snapshot/render_snapshot.h"

#ifdef XW_GL98
#include "xw/flight/replay/replay.h"
#include "xw/flight/feinput.h"

// Keep paused ticks for audio, input capture and resume timing. Settings
// are opaque, so there is no need to replay the room or flight underneath.
void __real_XwPresentation_EndFrame(void);
void __wrap_XwPresentation_EndFrame(void)
{
    if (!menu_open()) __real_XwPresentation_EndFrame();
}

// Esc in the flight recorder sets the legacy return-to-options flag. Its
// exit code (13) selects scene 363, which the modern frontend cannot open.
// Let the viewer restore the live checkpoint and cockpit as on normal exit.
// Standalone films never set this flag and retain their own exit behavior.
void __real_replay_replayinput(void);
void __wrap_replay_replayinput(void)
{
    __real_replay_replayinput();
    if (g_ReplayExitRequested && g_ReplayReturnToExistingCheckpoint) {
        g_ReplayReturnToExistingCheckpoint = 0;
        // The resumed input tick also processes the last recorder command.
        g_currentActionKey = 0;
    }
}
#endif

int Aeron_SetLogicalSize(int w, int h) { return w == 640 && h == 480; }
int Aeron_GetLogicalSize(int *w, int *h)
{
    if (w) *w = 640;
    if (h) *h = 480;
    return 1;
}
int Aeron_GetWindowSize(int *w, int *h) { return Aeron_GetLogicalSize(w, h); }
int Aeron_GetPresentationPixelSize(int *w, int *h) { return Aeron_GetLogicalSize(w, h); }
int Aeron_WarpMouseLogical(int x, int y) { return io_warp(x, y); }
int Aeron_SetRelativeMouseMode(int on)
{
    if (!io_relative(on)) return 0;
    g_aeron.relative_mouse_enabled = on;
    return 1;
}
int Aeron_RelativeMouseMode(void) { return g_aeron.relative_mouse_enabled; }
int Aeron_SetHostCursorVisible(int visible) { return !visible; }
void Aeron_RaiseWindow(void) {}
int Aeron_ShowMessageBox(const AeronMessageBoxOptions *opt, int *selected)
{
    fprintf(stderr, "%s: %s\n", opt->title, opt->message);
    if (opt->button_count != 1) return 0;
    if (selected) *selected = opt->buttons[0].id;
    return 1;
}
AeronRenderSubmission Aeron_SubmitPixelLayer(const AeronPixelLayerDesc *layer)
{
#ifdef XW_GL98
    return gl98_layer(layer);
#else
    return io_layer(layer);
#endif
}

static int play(int skip)
{
    AeronInputSnapshot *input = &g_aeron.input;
    *input = (AeronInputSnapshot){.window_width = 640, .window_height = 480, .has_focus = 1};
#ifdef XW_GL98
    if (!io_init(gl98_width, gl98_height)) return 1;
#else
    if (!io_init(640, 480)) return 1;
#endif
#ifdef XW_CAPTURE
    if (!capture_init()) { io_shutdown(); return 1; }
#endif
    if (!Aeron_AudioInit()) fprintf(stderr, "Audio unavailable\n");
    XwRenderSnapshot_Init();
    XwPort_SetSkipIntro(skip || XwConfig_Settings()->skip_intro);
    int status = 1;
    if (XwPort_Init(0)) {
        g_aeron.last_frame_us = Aeron_NowUs();
#if defined(XW_GL98) && !defined(XW_CAPTURE)
        int stats = getenv("XW_STATS") != NULL;
        unsigned presents = 0, flights = 0, triangles = 0;
        uint64_t start = g_aeron.last_frame_us;
        uint64_t deadline = getenv("XW_BENCH_SECONDS") ?
            start + (uint64_t)atoi(getenv("XW_BENCH_SECONDS")) * 1000000 : 0;
        uint64_t tick_us = 0, ui_start = start;
        unsigned polls = 0, idle = 0;
#endif
        while (!XwPort_ShouldQuit()) {
            Aeron_BeginInputFrame(input);
            if (!io_events(input)) break;
#ifdef XW_GL98
#ifdef XW_CAPTURE
            test_menu_input(input);
#endif
            if (!menu_input(input)) break;
#endif
            XwPresentation_MapHostPointer(input);
            uint64_t now = Aeron_NowUs(), elapsed = now - g_aeron.last_frame_us;
            g_aeron.last_frame_us = now;
#ifdef XW_CAPTURE
            elapsed = 16667;
#endif
            XwPort_Tick(elapsed > 250000 ? 250000 : (int32_t)elapsed);
            // Classic resources are ready synchronously. The desktop remaster
            // normally releases this wait after preparing its first GPU view.
            if (XwFlightLoading_Active()) XwFlightLoading_End();
#ifdef XW_GL98
            if (XwPort_ConsumeSettingsRequest()) menu_request();
#else
            XwPort_ConsumeSettingsRequest();
#endif
            if (XwPort_ShouldQuit()) break;
#ifdef XW_GL98
            if (menu_open()) {
                if (!menu_draw()) {
                    XwPort_Fail("Settings display failed");
                    break;
                }
            } else
#endif
                XwPresentation_SubmitCursor();
#ifdef XW_GL98
            int ui=gl98_finish_ui();
#ifdef XW_CAPTURE
            test_menu_frame(ui);
#else
            io_menu_timing(ui!=GL98_NORMAL);
            if (deadline && now>=deadline) break;
            // Count input and frontend work even when the last image stays on screen.
            if (stats) {
                ++polls;
                idle += ui==GL98_UI_IDLE;
                if (now - ui_start >= 3000000) {
                    double seconds = (now - ui_start) / 1e6;
                    if (gl98_room_draws || idle || gl98_cursor_moves)
                        fprintf(stderr, "OpenXW UI/s: %.1f polls, %.1f room frames, %.1f room uploads, "
                                "%.1f cursor moves, %.1f swaps, %.1f idle\n",
                                polls / seconds, gl98_room_draws / seconds, gl98_room_uploads / seconds,
                                gl98_cursor_moves / seconds, (polls - idle) / seconds, idle / seconds);
                    polls = idle = gl98_room_draws = gl98_room_uploads = gl98_cursor_moves = 0;
                    ui_start = now;
                }
            }
            if (ui==GL98_UI_IDLE) continue;
#endif
#endif
#ifdef XW_CAPTURE
            int result = capture_present(gl98_take_triangles(), gl98_take_indexed());
            if (!result) break;
            if (result < 0) {
#else
#ifdef XW_GL98
            unsigned n = gl98_take_triangles();
            if (stats) {
                tick_us += Aeron_NowUs() - now;
                ++presents;
                flights += gl98_take_indexed() || n != 0;
                triangles += n;
                if (now - start >= 3000000) {
                    double seconds = (now - start) / 1e6;
                    fprintf(stderr, "OpenXW %.1f presents/s, %.1f new frames/s, %u triangles in %.2fs\n",
                            presents / seconds, flights / seconds, triangles, seconds);
                    fprintf(stderr, "tick %.2fms, layer %.2fms, upload %.2fms, read %.2fms, sync %.2fms\n",
                            tick_us / (presents * 1000.), gl98_times[0] / (presents * 1000.),
                            gl98_times[1] / (presents * 1000.), gl98_times[2] / (presents * 1000.),
                            gl98_times[3] / (presents * 1000.));
#ifdef XW_AUDIO_PROFILE
                    audio_report(seconds);
#endif
                    if (gl98_cockpits)
                        fprintf(stderr, "cockpit %.2fms, %.1f pixels per frame (%u uploads, %u cockpits, %u speed glyphs)\n",
                            gl98_times[4] / (gl98_cockpits * 1000.), (double)gl98_pixels / gl98_cockpits,
                            gl98_updates, gl98_cockpits, hud_speed_glyphs);
                    if (gl98_stars) fprintf(stderr, "Starfield: %u points\n", gl98_stars);
                    dos_visibility_report();
                    gl98_stars = 0;
                    gl98_updates = gl98_cockpits = gl98_pixels = hud_speed_glyphs = 0;
                    tick_us = 0;
                    memset(gl98_times, 0, sizeof gl98_times);
                    presents = flights = triangles = 0;
                    start = now;
                }
            }
#endif
            if (!io_present()) {
#endif
                XwPort_Fail("Could not present frame");
                break;
            }
        }
        status = XwPort_GetExitCode();
    }
    XwPort_Shutdown();
    XwRenderSnapshot_Shutdown();
    Aeron_AudioShutdown();
#ifdef XW_GL98
    gl98_shutdown();
#endif
#ifdef XW_CAPTURE
    capture_shutdown();
#endif
    io_shutdown();
    return status;
}

#ifndef XW_GL98
static int self_test(void)
{
    if (!io_init(640, 480)) return 1;
    int ok = io_test();
    if (ok) puts("Indexed frame and keyboard edges passed");
    if (Aeron_AudioInit()) {
        int16_t samples[512] = {0};
        AeronAudioStream stream = Aeron_AudioStreamOpen(48000, 2, AERON_PCM_S16, 1024, 1.0f);
        ok = ok && stream && Aeron_AudioStreamWrite(stream, samples, 256) == 256;
        Aeron_AudioStreamPlay(stream);
        for (int i = 0; i < 100 && !Aeron_AudioStreamConsumedFrames(stream); ++i) SDL_Delay(10);
        ok = ok && Aeron_AudioStreamConsumedFrames(stream) == 256;
        Aeron_AudioStreamClose(stream);
        Aeron_AudioShutdown();
        if (ok) puts("Audio callback passed");
    } else ok = 0;
    io_shutdown();
    return !ok;
}

#endif
int main(int argc, char **argv)
{
#ifndef XW_GL98
    if (argc == 2 && !strcmp(argv[1], "--self-test")) {
        if (!SDL_Init(0)) return 1;
        int result = self_test();
        SDL_Quit();
        return result;
    }
#endif
    const char *data = getenv("XW_DATA"), *user = getenv("XW_USER");
    int check = argc == 2 && !strcmp(argv[1], "--check-installation");
    int skip = argc == 2 && !strcmp(argv[1], "--skip-intro");
    if (!data || !user || (argc > 1 && !check && !skip)) {
        fprintf(stderr, "Set XW_DATA and XW_USER. Usage: openxw [--check-installation|--skip-intro]\n");
        return 2;
    }
    if (!SDL_Init(0)) return 1;
#ifdef XW_GL98
    int status = editions_open(data, user, check, play, skip);
#else
    char error[1024] = {0};
    XwInstallation cd = {0};
    const char *resources = "resources";
    AeronVfs *vfs = AeronVfs_Create(&(AeronVfsConfig){
        .resource_root = resources, .user_root = user, .asset_root = data });
    XwStorage_Bind(vfs);
    int status = 1;
    if (vfs && XwConfig_Load(vfs, error, sizeof error) &&
        XwInstallation_Open(&cd, XW_EDITION, data, error, sizeof error)) {
        XwStorage_BindInstallations(NULL, cd.vfs, NULL);
        printf("OpenXW: validated %d installation at %s\n", XwGameVersion_Year(XW_EDITION), cd.root);
        status = check ? 0 : play(skip);
        XwStorage_BindInstallations(NULL, NULL, NULL);
    } else {
        fprintf(stderr, "OpenXW: %s\n", *error ? error : SDL_GetError());
    }
    XwInstallation_Close(&cd);
    XwConfig_Shutdown();
    XwStorage_Bind(NULL);
    AeronVfs_Destroy(vfs);
#endif
    SDL_Quit();
    return status;
}
