/* turn.h - A screen on its side (Settings, Display, Screen orientation; 0.47.0): the parts without drawing, for
 * ui.c, config.c and the host check tests/turntest.c.
 *
 * The screen's turn is the way the SCREEN is turned as its viewer sees it: clockwise (CW) or counter-clockwise
 * (CCW), the words MiSTer's arcade cores use for a cabinet's monitor. Pinedra Collection then draws itself turned
 * the other way in the same signal, so that it stands upright on that screen. Its space is 600 units wide there
 * and as tall as the signal's width gives. */
#ifndef PND_CONFIG_TURN_H
#define PND_CONFIG_TURN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

enum { UI_UPRIGHT, UI_CW, UI_CCW };

/* The turn MiSTer.ini's osd_rotate stands for. MiSTer's main program turns its own menu by it: 1 ("rotate
 * right") draws the menu for a screen turned clockwise, 2 ("rotate left") for one turned counter-clockwise (the
 * OSD module then reads its text along the signal's columns, upward for 1 and downward for 2). 3 follows an
 * arcade game's own direction, which is nothing a title here has: as 0 */
static inline int turn_of_osd_rotate(int r) { return r == 1 ? UI_CW : r == 2 ? UI_CCW : UI_UPRIGHT; }

/* A number MiSTer.ini (PATH) gives KEY in its [MiSTer] section or in a section for this core ([Pinedra...]),
 * the last such line as MiSTer's main program takes it. DEF without one */
static inline int ini_number(const char *path, const char *key, int def)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return def;
    char line[256];
    int in = 0, v = def;
    size_t k = strlen(key);
    while (fgets(line, sizeof line, f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '[')
            in = !strncasecmp(p, "[MiSTer]", 8) || !strncasecmp(p, "[Pinedra", 8);
        else if (in && !strncasecmp(p, key, k)) {
            char *eq = strchr(p, '=');
            if (eq)
                v = atoi(eq + 1);
        }
    }
    fclose(f);
    return v;
}

/* The turned space of a framebuffer W x H pixels: 600 units along the framebuffer's height, which is the width
 * its viewer sees */
static inline void turn_space(int W, int H, float *w, float *h, float *px)
{
    *w = 600;
    *px = H / *w;
    *h = W / *px;
}

/* glScissor's box (its lower left corner and its size, in the framebuffer's pixels) for the space's rectangle
 * x, y, w, h (units, y down), the space w_all x h_all units of px pixels each */
static inline void turn_scissor(int turn, float w_all, float h_all, float px, float x, float y, float w, float h,
                                int box[4])
{
    if (turn == UI_CW) {                /* the space's top left is the framebuffer's lower left */
        box[0] = (int)(y * px), box[1] = (int)(x * px);
        box[2] = (int)(h * px), box[3] = (int)(w * px);
    } else if (turn == UI_CCW) {        /* the space's top left is the framebuffer's upper right */
        box[0] = (int)((h_all - (y + h)) * px), box[1] = (int)((w_all - (x + w)) * px);
        box[2] = (int)(h * px), box[3] = (int)(w * px);
    } else {
        box[0] = (int)(x * px), box[1] = (int)((h_all - (y + h)) * px);
        box[2] = (int)(w * px), box[3] = (int)(h * px);
    }
}

/* A way in the signal (0 left, 1 right, 2 up, 3 down) as the viewer of the turned screen sees it: a screen
 * turned clockwise shows the signal's left at the top and its top at the right */
static inline const char *turn_seen(int turn, int way)
{
    static const char *const SEEN[3][4] = { { "left", "right", "up", "down" }, { "up", "down", "right", "left" },
                                            { "down", "up", "left", "right" } };
    return SEEN[turn == UI_CW ? 1 : turn == UI_CCW ? 2 : 0][way & 3];
}

#endif
