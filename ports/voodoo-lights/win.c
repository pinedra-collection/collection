/* win.c - Voodoo Lights' program on the MiSTer, in place of the original's win.c (build.sh compiles this
 * one and leaves the original's out). The original changed the desktop to 800 x 600 in 16 bits, opened a
 * Win32 window and ran the message loop from WinMain, the screensaver's entry ("/p", the preview, returned
 * at once), and ended at a key, a mouse move or a change of focus after its first 2 s.
 *
 * Here: main(), a loop of one step every 40 ms (the original's 25 frames a second: VL_FRAME_MS), and the
 * end at any key or button after the first 2 s (the backend reads the input), or after --seconds or
 * --frames. The window is opened by the Glide shim (grSstWinOpen, from hw_InitHardware), as the Voodoo's
 * picture was, at -s's size. win.h's two calls for the original's code: its debug text on stderr with
 * VL_DEBUG=1, its error boxes as a line on stderr. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <glide.h>

#include "defines.h"
#include "win.h"
#include "hw.h"
#include "main.h"
#include "vl_backend.h"

void win_printf(char *msg)
{
    if (getenv("VL_DEBUG"))
        fprintf(stderr, "%s\n", msg);
}

void win_MessageBox(Bool Fatal, char *Title, char *Body)
{
    fprintf(stderr, "%s: %s\n", Title, Body);
    hw_ShutdownHardware();
    if (Fatal)
        exit(1);
}

/* the textures without VoodooLights_Texture_Path (the original's variable, which run.sh sets to the data
 * folder's textures/): textures/ beside the program (main.c) */
void win_DefaultTexturePath(char *buf, int size)
{
    char exe[512];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    char *slash;

    if (n > 0) {
        exe[n] = 0;
        slash = strrchr(exe, '/');
        if (slash) {
            *slash = 0;
            snprintf(buf, size, "%s/textures", exe);
            return;
        }
    }
    snprintf(buf, size, "./textures");
}

static void usage(const char *argv0)
{
    printf("Voodoo Lights (1997, Sergio Duarte) on SDL2 and OpenGL 1.x\n"
           "usage: %s [-s WxH] [--seconds N] [--frames N]\n"
           "  -s WxH        the window's size (without: full screen at the desktop's mode)\n"
           "  --seconds N   end after N seconds (without: at a key or a button)\n"
           "  --frames N    end after N frames (40 ms each)\n"
           "Environment: VoodooLights_Texture_Path (without: textures/ beside the program),\n"
           "  VL_STRETCH=1 fills the window instead of keeping 4:3, VL_NOMIPMAP=1 no mipmaps,\n"
           "  VL_NO_COLOR_ARRAY=1 a colour per draw (if the colours look wrong), VL_DEBUG=1 debug text.\n", argv0);
}

int main(int argc, char **argv)
{
    long seconds = 0, max_frames = 0, frames = 0;
    uint32_t start, next;
    int w, h;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-s") && i + 1 < argc && sscanf(argv[i + 1], "%dx%d", &w, &h) == 2 && w > 0 && h > 0) {
            be_window_size(w, h);
            i++;
        } else if (!strcmp(argv[i], "--seconds") && i + 1 < argc) {
            seconds = atol(argv[++i]);
        } else if (!strcmp(argv[i], "--frames") && i + 1 < argc) {
            max_frames = atol(argv[++i]);
        } else {
            usage(argv[0]);
            return strcmp(argv[i], "--help") && strcmp(argv[i], "-h") ? 2 : 0;
        }
    }

    main_InitModule();

    start = next = plat_ticks_ms();
    for (;;) {
        uint32_t now;

        if (plat_should_quit())
            break;
        now = plat_ticks_ms();
        if (seconds > 0 && now - start >= (uint32_t)seconds * 1000u)
            break;
        if (max_frames > 0 && frames >= max_frames)
            break;

        if ((int32_t)(next - now) > 0) {    /* the next 40 ms not there yet: wait, reading the input */
            uint32_t wait = next - now;
            plat_delay(wait > 5 ? 5 : wait);
            continue;
        }

        main_MainLoop();                    /* the last frame swapped, then one step simulated and drawn */
        frames++;

        next += VL_FRAME_MS;
        now = plat_ticks_ms();
        if ((int32_t)(now - next) > 4 * VL_FRAME_MS)
            next = now;                     /* too slow: the screensaver slows down, no steps to catch up */
    }

    hw_ShutdownHardware();
    plat_report(frames, stdout);
    return 0;
}
