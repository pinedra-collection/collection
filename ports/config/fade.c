/* fade.c - the fade bands (fade.h): a triangle cut at the bands' edges, every value along the cut edges, each
 * corner's alpha times the bands' at its height. Linear between two cuts, so exact across each part (two bands
 * that overlap would make it a product there: drawn close to it). */
#include <math.h>

#include "fade.h"

static int ton, bon;
static float t0, t1, ts, b0, b1, bs;

static float clamp1(float s) { return s > 1 ? 1 : s; }

void fade_top(float a, float b, float s)
{
    ts = clamp1(s), ton = b > a && ts > 0, t0 = a, t1 = b;
}

void fade_bottom(float a, float b, float s)
{
    bs = clamp1(s), bon = b > a && bs > 0, b0 = a, b1 = b;
}

void fade_off(void) { ton = bon = 0; }

int fade_on(void) { return ton || bon; }

/* the bands' alpha at a height */
static float k_at(float y)
{
    float k = 1;
    if (ton)
        k *= y >= t1 ? 1 : y <= t0 ? 1 - ts : 1 - ts * (t1 - y) / (t1 - t0);
    if (bon)
        k *= y <= b0 ? 1 : y >= b1 ? 1 - bs : 1 - bs * (y - b0) / (b1 - b0);
    return k;
}

static fd_vert mix(const fd_vert *a, const fd_vert *b, float t)
{
    fd_vert r = { a->x + (b->x - a->x) * t, a->y + (b->y - a->y) * t, a->z + (b->z - a->z) * t,
                  a->u + (b->u - a->u) * t, a->v + (b->v - a->v) * t, a->r + (b->r - a->r) * t,
                  a->g + (b->g - a->g) * t, a->b + (b->b - a->b) * t, a->a + (b->a - a->a) * t };
    return r;
}

/* the polygon's part on one side of y = at (below: y >= at kept, else y <= at); its corners out, their number */
static int cut(const fd_vert *in, int n, fd_vert *out, float at, int below)
{
    int m = 0;
    for (int i = 0; i < n; i++) {
        const fd_vert *a = &in[i], *b = &in[(i + 1) % n];
        int ia = below ? a->y >= at : a->y <= at, ib = below ? b->y >= at : b->y <= at;
        if (ia)
            out[m++] = *a;
        if (ia != ib)
            out[m++] = mix(a, b, (at - a->y) / (b->y - a->y));
    }
    return m;
}

static void put(const fd_vert *p, void (*out)(const fd_vert *))
{
    fd_vert q = *p;
    q.a *= k_at(p->y);
    out(&q);
}

void fade_triangle(const fd_vert *t, void (*out)(const fd_vert *))
{
    float lo = fminf(t[0].y, fminf(t[1].y, t[2].y)), hi = fmaxf(t[0].y, fmaxf(t[1].y, t[2].y));
    if ((!ton || lo >= t1) && (!bon || hi <= b0)) {
        for (int i = 0; i < 3; i++)
            out(&t[i]);
        return;
    }
    /* the cuts, top to bottom, and the parts between them (and beyond the first and the last) */
    float lv[4];
    int nl = 0;
    if (ton)
        lv[nl++] = t0, lv[nl++] = t1;
    if (bon)
        lv[nl++] = b0, lv[nl++] = b1;
    for (int i = 1; i < nl; i++)
        for (int j = i; j > 0 && lv[j] < lv[j - 1]; j--) {
            float x = lv[j];
            lv[j] = lv[j - 1], lv[j - 1] = x;
        }
    for (int part = 0; part <= nl; part++) {
        /* at most five corners a part, drawn as a fan; a part the bands take away wholly is left out */
        fd_vert a[5], b[5];
        const fd_vert *p = t;
        int n = 3;
        if (part > 0) {
            n = cut(p, n, a, lv[part - 1], 1);
            p = a;
        }
        if (part < nl) {
            n = cut(p, n, b, lv[part], 0);
            p = b;
        }
        if (n < 3)
            continue;
        int seen = 0;
        for (int i = 0; i < n; i++)
            seen |= k_at(p[i].y) > 0;
        if (!seen)
            continue;
        for (int i = 1; i + 1 < n; i++) {
            put(&p[0], out);
            put(&p[i], out);
            put(&p[i + 1], out);
        }
    }
}
