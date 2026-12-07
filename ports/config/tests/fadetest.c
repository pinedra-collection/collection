/* fadetest.c - the fade bands (fade.c): rectangles and a loose triangle across the top band, the bottom band and
 * both, each part's corners checked against the bands' alpha at their heights, the parts' area against what is
 * drawn, the texture coordinates against the shape's own mapping. Run by tests/run.sh. */
#include <math.h>
#include <stdio.h>

#include "../fade.h"

static fd_vert got[512];
static int ngot, bad;
static float T0, T1, TS, B0, B1, BS;    /* the bands as set (S 0: none) */

static void out(const fd_vert *p) { if (ngot < 512) got[ngot++] = *p; }

static void check(int ok, const char *what)
{
    if (!ok) {
        printf("FAILED: %s\n", what);
        bad = 1;
    }
}

static void bands(float t0, float t1, float ts, float b0, float b1, float bs)
{
    T0 = t0, T1 = t1, TS = ts, B0 = b0, B1 = b1, BS = bs;
    fade_off();
    if (ts > 0)
        fade_top(t0, t1, ts);
    if (bs > 0)
        fade_bottom(b0, b1, bs);
}

/* the bands' alpha at y for a corner drawn with alpha 1, worked out on its own */
static float want(float y)
{
    float k = 1;
    if (TS > 0)
        k *= 1 - TS * (y >= T1 ? 0 : y <= T0 ? 1 : (T1 - y) / (T1 - T0));
    if (BS > 0)
        k *= 1 - BS * (y <= B0 ? 0 : y >= B1 ? 1 : (y - B0) / (B1 - B0));
    return k;
}

static float area(void)
{
    float sum = 0;
    for (int i = 0; i + 2 < ngot; i += 3)
        sum += fabsf((got[i + 1].x - got[i].x) * (got[i + 2].y - got[i].y) -
                     (got[i + 2].x - got[i].x) * (got[i + 1].y - got[i].y)) / 2;
    return sum;
}

/* a rectangle x 0..10, y ya..yb as two triangles, u = x / 10, v = (y - ya) / (yb - ya), alpha 1 */
static float ya_, yb_;
static void rect(float ya, float yb)
{
    fd_vert c[4] = { { 0, ya, 0, 0, 0, 1, 1, 1, 1 }, { 10, ya, 0, 1, 0, 1, 1, 1, 1 },
                     { 10, yb, 0, 1, 1, 1, 1, 1, 1 }, { 0, yb, 0, 0, 1, 1, 1, 1, 1 } };
    fd_vert t1[3] = { c[0], c[1], c[2] }, t2[3] = { c[0], c[2], c[3] };
    ya_ = ya, yb_ = yb, ngot = 0;
    fade_triangle(t1, out);
    fade_triangle(t2, out);
}

/* every corner: the bands' alpha, the rectangle's texture coordinates, inside it; whole triangles; the area */
static void rect_ok(float want_area, const char *what)
{
    char msg[200];
    for (int i = 0; i < ngot; i++) {
        snprintf(msg, sizeof msg, "%s: corner %d (y %.2f) alpha %.4f, the bands' %.4f", what, i, got[i].y, got[i].a,
                 want(got[i].y));
        check(fabsf(got[i].a - want(got[i].y)) < 1e-4f, msg);
        snprintf(msg, sizeof msg, "%s: corner %d's texture coordinates off the rectangle's", what, i);
        check(fabsf(got[i].u - got[i].x / 10) < 1e-4f && fabsf(got[i].v - (got[i].y - ya_) / (yb_ - ya_)) < 1e-4f, msg);
        snprintf(msg, sizeof msg, "%s: corner %d outside the rectangle", what, i);
        check(got[i].y >= ya_ - 1e-3f && got[i].y <= yb_ + 1e-3f, msg);
    }
    snprintf(msg, sizeof msg, "%s: %d corners, not whole triangles", what, ngot);
    check(ngot % 3 == 0, msg);
    snprintf(msg, sizeof msg, "%s: area %.3f, %.3f wanted", what, area(), want_area);
    check(fabsf(area() - want_area) < 1e-2f, msg);
}

int main(void)
{
    /* none: as drawn */
    bands(0, 0, 0, 0, 0, 0);
    check(!fade_on(), "off without a band");
    rect(50, 200);
    check(ngot == 6, "off: the two triangles as they were");
    rect_ok(1500, "off");

    /* the bottom band, full: nothing below it */
    bands(0, 0, 0, 100, 140, 1);
    check(fade_on(), "on with a band");
    rect(50, 200);
    rect_ok(900, "bottom, s 1");
    for (int i = 0; i < ngot; i++)
        check(got[i].y <= 140 + 1e-3f, "bottom, s 1: nothing below the band");
    /* half: below it too, at half */
    bands(0, 0, 0, 100, 140, 0.5f);
    rect(50, 200);
    rect_ok(1500, "bottom, s 0.5");
    /* wholly above: as drawn; wholly below with s 1: nothing; inside: all of it */
    bands(0, 0, 0, 100, 140, 1);
    rect(10, 90);
    check(ngot == 6 && got[0].a == 1, "above the bottom band: the triangles as they were");
    rect_ok(800, "above the bottom band");
    rect(150, 190);
    check(ngot == 0, "below the bottom band with s 1: nothing");
    rect(110, 130);
    rect_ok(200, "in the bottom band");

    /* the top band, full: nothing above it; at 0.3: above it at 0.7 */
    bands(20, 60, 1, 0, 0, 0);
    rect(0, 100);
    rect_ok(800, "top, s 1");
    for (int i = 0; i < ngot; i++)
        check(got[i].y >= 20 - 1e-3f, "top, s 1: nothing above the band");
    bands(20, 60, 0.3f, 0, 0, 0);
    rect(0, 100);
    rect_ok(1000, "top, s 0.3");
    bands(20, 60, 1, 0, 0, 0);
    rect(70, 90);
    check(ngot == 6 && got[0].a == 1, "below the top band: the triangles as they were");

    /* both bands, a rectangle through both */
    bands(20, 60, 1, 100, 140, 0.6f);
    rect(0, 200);
    rect_ok(1800, "both bands");
    bands(20, 60, 0.4f, 100, 140, 1);
    rect(0, 200);
    rect_ok(1400, "both bands, the other way");

    /* a triangle with a corner on the bottom band's edge and one across its end */
    {
        bands(0, 0, 0, 100, 140, 1);
        fd_vert t[3] = { { 0, 100, 0, 0, 0, 1, 1, 1, 1 }, { 10, 160, 0, 1, 1, 1, 1, 1, 1 }, { 0, 160, 0, 0, 1, 1, 1, 1, 1 } };
        ngot = 0, fade_triangle(t, out);
        char msg[120];
        float w = 0.5f * 40 * (40.0f / 60 * 10);
        snprintf(msg, sizeof msg, "a corner on the edge: area %.3f, %.3f wanted", area(), w);
        check(fabsf(area() - w) < 1e-2f, msg);
        for (int i = 0; i < ngot; i++)
            check(fabsf(got[i].a - want(got[i].y)) < 1e-4f, "a corner on the edge: alpha");
    }
    if (!bad)
        printf("fadetest: all checks passed\n");
    return bad;
}
