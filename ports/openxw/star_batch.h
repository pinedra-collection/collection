#pragma once
// Shared by the standalone OpenTIE and OpenXW ports. The game decides
// which pixels survive clipping, collision and cockpit masking. Only
// accepted points enter this batch. No random state or frame history.
#include <pinedra_gl.h>
#include <math.h>
#include <stdint.h>

enum { STAR_POINTS = 3072, STAR_HALOS = 768 };
typedef struct { float pos[4]; uint8_t rgba[4]; } StarVertex;
typedef struct {
    unsigned count, indexed;
    StarVertex vertices[STAR_HALOS * 5];
    uint16_t indices[STAR_HALOS * 12];
} StarHalos;
typedef struct {
    unsigned count;
    StarVertex points[STAR_POINTS];
    StarHalos halos;
} StarBatch;

static inline void stars_reset(StarBatch *b)
{
    b->count = b->halos.count = 0;
}

// Stable across clipping and turns. Use the original star index, never
// the position in the visible list. Keep the game's intensity for color.
static inline int star_has_halo(uint32_t id)
{
    return (id * UINT32_C(2654435761) >> 24) < 40;
}

static inline void star_halo(StarHalos *h, float x, float y, uint8_t brightness)
{
    if (h->count >= STAR_HALOS || brightness < 32) return;
    unsigned n = h->count++, base = 5*n;
    if (n == h->indexed) {
        // Four triangles share the center and the four edge vertices.
        // Generate indices once, even across missions and mode changes.
        static const uint8_t fan[12] = {0,1,2, 0,2,3, 0,3,4, 0,4,1};
        for (int i=0; i<12; ++i) h->indices[n*12+i] = base + fan[i];
        ++h->indexed;
    }
    StarVertex *v = h->vertices + base;
    float r = 1.35f + brightness*.008f, b = brightness*.55f;
    v[0] = (StarVertex){{x,y,0,1},{(uint8_t)(.72f*b),(uint8_t)(.85f*b),(uint8_t)b,255}};
    v[1] = (StarVertex){{x+r,y,0,1},{0,0,0,255}};
    v[2] = (StarVertex){{x,y+r,0,1},{0,0,0,255}};
    v[3] = (StarVertex){{x-r,y,0,1},{0,0,0,255}};
    v[4] = (StarVertex){{x,y-r,0,1},{0,0,0,255}};
}

static inline void stars_add(StarBatch *b, float px, float py, float scale,
                             uint16_t color, int rgb565, unsigned id, int glow)
{
    if (b->count >= STAR_POINTS) return;
    float x = floorf(px*scale)+.5f, y = floorf(py*scale)+.5f;
    unsigned gmask = rgb565 ? 63 : 31;
    uint8_t r = ((color >> (10+rgb565)) & 31)*255/31;
    uint8_t g = ((color >> 5) & gmask)*255/gmask;
    uint8_t blue = (color & 31)*255/31;
    b->points[b->count++] = (StarVertex){{x,y,0,1},{r,g,blue,255}};
    if (glow && star_has_halo(id)) star_halo(&b->halos,x,y,r);
}

static inline void star_arrays(const StarVertex *v)
{
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_ALPHA_TEST);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(4,GL_FLOAT,sizeof *v,v->pos);
    glColorPointer(4,GL_UNSIGNED_BYTE,sizeof *v,v->rgba);
}

static inline void star_halos_draw(const StarHalos *h)
{
    if (!h->count) return;
    star_arrays(h->vertices);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE,GL_ONE);
    glDrawElements(GL_TRIANGLES,12*h->count,GL_UNSIGNED_SHORT,h->indices);
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
}

static inline void stars_draw(const StarBatch *b)
{
    if (!b->count) return;
    star_halos_draw(&b->halos);
    star_arrays(b->points);
    glDisable(GL_BLEND);
    glPointSize(1);
    glDrawArrays(GL_POINTS,0,b->count);
    glEnable(GL_TEXTURE_2D);
}
