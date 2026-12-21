/* turntest.c - A screen on its side (../turn.h): the turn MiSTer.ini's osd_rotate stands for and how the
 * file is read, the turned space, the clip box against the drawing's own transform, and the ways as the
 * viewer of a turned screen sees them. Built and run on the PC:
 *
 *     cc -std=gnu11 -Wall -Wextra -o /tmp/turntest ports/config/tests/turntest.c -lm && /tmp/turntest */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../turn.h"

static int bad;
#define CHECK(c, ...) do { if (!(c)) { printf("FAILED: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)

static int ini(const char *text)
{
    char p[] = "/tmp/turntest.XXXXXX";
    int fd = mkstemp(p);
    if (fd < 0)
        return -99;
    if (write(fd, text, strlen(text)) != (ssize_t)strlen(text)) {
        close(fd);
        return -99;
    }
    close(fd);
    int r = ini_number(p, "osd_rotate", 0);
    unlink(p);
    return r;
}

/* Where the drawing puts a point of the space: ui_begin's projection is the turn (glRotatef by +90 degrees
 * about z for CW, -90 for CCW) times glOrtho(0, w, h, 0), so the point's normalised place is the orthographic
 * one, turned, and the framebuffer's pixel follows from that (its origin the lower left) */
static void drawn(int turn, float w, float h, int W, int H, float x, float y, float *fx, float *fy)
{
    float nx = 2 * x / w - 1, ny = 1 - 2 * y / h, X = nx, Y = ny;
    if (turn == UI_CW)
        X = -ny, Y = nx;
    else if (turn == UI_CCW)
        X = ny, Y = -nx;
    *fx = (X + 1) / 2 * W;
    *fy = (Y + 1) / 2 * H;
}

int main(void)
{
    /* osd_rotate */
    CHECK(turn_of_osd_rotate(0) == UI_UPRIGHT && turn_of_osd_rotate(1) == UI_CW && turn_of_osd_rotate(2) == UI_CCW &&
          turn_of_osd_rotate(3) == UI_UPRIGHT && turn_of_osd_rotate(7) == UI_UPRIGHT, "osd_rotate's turns");
    CHECK(ini("[MiSTer]\nvideo_mode=8\nosd_rotate=1           ; turned\n") == 1, "a plain line");
    CHECK(ini("[MiSTer]\n  osd_rotate = 2\n") == 2, "blanks around it");
    CHECK(ini("[MiSTer]\n;osd_rotate=1\n") == 0, "a line commented out");
    CHECK(ini("[MiSTer]\nosd_rotate=1\n[Pinedra Collection]\nosd_rotate=2\n") == 2, "this core's section after the general one");
    CHECK(ini("[MiSTer]\nosd_rotate=1\n[Menu]\nosd_rotate=2\n[arcade_vertical]\nosd_rotate=2\n") == 1, "other cores' sections");
    CHECK(ini("osd_rotate=1\n") == 0, "a line before any section");
    CHECK(ini("") == 0, "an empty file");
    CHECK(ini_number("/nonexistent/MiSTer.ini", "osd_rotate", 5) == 5, "no file: the default");

    /* the space: 600 units wide, whole in the framebuffer */
    static const int SIZES[][2] = { { 640, 480 }, { 960, 540 }, { 1024, 768 }, { 1280, 720 }, { 512, 384 } };
    for (unsigned s = 0; s < sizeof SIZES / sizeof SIZES[0]; s++) {
        int W = SIZES[s][0], H = SIZES[s][1];
        float w, h, px;
        turn_space(W, H, &w, &h, &px);
        CHECK(w == 600 && fabsf(w * px - H) < 0.01f && fabsf(h * px - W) < 0.01f, "the space of %d x %d: %g x %g, %g", W, H, w, h, px);
        /* a clip box is where the drawing puts its rectangle, for both turns */
        static const float R[][4] = { { 0, 0, 600, 100 }, { 26, 138, 548, 300 }, { 300, 400, 120, 77 }, { 0, 0, 1, 1 } };
        for (int turn = UI_CW; turn <= UI_CCW; turn++)
            for (unsigned r = 0; r < sizeof R / sizeof R[0]; r++) {
                float x = R[r][0], y = R[r][1], rw = r ? R[r][2] : w, rh = r == 3 ? h : R[r][3];
                if (r == 3)
                    rw = w;             /* the whole space */
                int b[4];
                turn_scissor(turn, w, h, px, x, y, rw, rh, b);
                float ax, ay, bx, by;
                drawn(turn, w, h, W, H, x, y, &ax, &ay);
                drawn(turn, w, h, W, H, x + rw, y + rh, &bx, &by);
                float lx = fminf(ax, bx), ly = fminf(ay, by), hx = fmaxf(ax, bx), hy = fmaxf(ay, by);
                CHECK(fabsf(b[0] - lx) < 1.01f && fabsf(b[1] - ly) < 1.01f && fabsf(b[0] + b[2] - hx) < 2.01f &&
                      fabsf(b[1] + b[3] - hy) < 2.01f,
                      "%d x %d, turn %d, rectangle %u: the box %d %d %d %d, drawn %g %g to %g %g", W, H, turn, r, b[0],
                      b[1], b[2], b[3], lx, ly, hx, hy);
                CHECK(b[0] >= 0 && b[1] >= 0 && b[0] + b[2] <= W && b[1] + b[3] <= H, "%d x %d, turn %d, rectangle %u: outside",
                      W, H, turn, r);
            }
    }
    /* a screen that stands as usual: glScissor's box of before */
    {
        int b[4];
        turn_scissor(UI_UPRIGHT, 800, 600, 0.8f, 26, 98, 748, 448, b);
        CHECK(b[0] == (int)(26 * 0.8f) && b[1] == (int)((600 - (98 + 448)) * 0.8f) && b[2] == (int)(748 * 0.8f) &&
              b[3] == (int)(448 * 0.8f), "the box on a screen that stands as usual");
    }

    /* the ways as seen: a step in the signal, drawn through the turn the screen itself makes (a screen turned
     * clockwise shows the signal's picture turned clockwise: x, y with y up becomes y, -x) */
    static const float STEP[4][2] = { { -1, 0 }, { 1, 0 }, { 0, 1 }, { 0, -1 } };      /* left, right, up, down */
    for (int turn = UI_UPRIGHT; turn <= UI_CCW; turn++)
        for (int way = 0; way < 4; way++) {
            float x = STEP[way][0], y = STEP[way][1], sx = x, sy = y;
            if (turn == UI_CW)
                sx = y, sy = -x;
            else if (turn == UI_CCW)
                sx = -y, sy = x;
            const char *want = sx < 0 ? "left" : sx > 0 ? "right" : sy > 0 ? "up" : "down";
            CHECK(!strcmp(turn_seen(turn, way), want), "turn %d, way %d: %s, seen %s", turn, way, turn_seen(turn, way), want);
        }
    if (!bad)
        printf("turntest: ok\n");
    return bad;
}
