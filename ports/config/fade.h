/* fade.h - Pinedra Collection's fade bands: what is drawn fades out toward an edge (ui.h's ui_fade_top and
 * ui_fade_band). Each triangle is cut at the bands' edges, so the fade is the bands' whatever the shape. The top
 * band: from y0 down to y1 the alpha rises linearly from 1 - s to 1, above y0 it is 1 - s. The bottom band: from y0
 * down to y1 it falls linearly from 1 to 1 - s, below y1 it is 1 - s. With s 1 nothing is drawn beyond a band. */
#ifndef FADE_H
#define FADE_H

typedef struct { float x, y, z, u, v, r, g, b, a; } fd_vert;

void fade_top(float y0, float y1, float s);     /* y1 <= y0 or s <= 0: none */
void fade_bottom(float y0, float y1, float s);
void fade_off(void);
int fade_on(void);
/* the triangle's parts, each corner's alpha as its height says, out a corner at a time (three a triangle) */
void fade_triangle(const fd_vert *t, void (*out)(const fd_vert *p));

#endif
