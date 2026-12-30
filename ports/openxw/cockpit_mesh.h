#pragma once
// Shared by the Modern 640x480 cockpit paths in OpenTIE and OpenXW.
// Only skip whole tiles whose one-texel filter border is transparent too.
#include <pinedra_gl.h>
#include <stdint.h>

enum { PANEL_RUNS=96, PANEL_QUADS=160 };
typedef struct { int x,y,right,bottom; } PanelRun;
typedef struct { float x,y,z,w,u,v; } PanelVertex;
typedef struct {
    PanelRun runs[PANEL_RUNS];
    unsigned run_count, skipped;
    int quads;
    PanelVertex vertices[PANEL_QUADS*4];
    uint16_t indices[PANEL_QUADS*6];
} CockpitMesh;

static inline int panel_tile_visible(const uint8_t *mask, int pitch, int x, int y, int tile)
{
    int right=x+tile, bottom=y+tile;
    if (right<640) ++right;
    if (bottom<480) ++bottom;
    for (int j=y ? y-1 : 0; j<bottom; ++j)
        for (int i=x ? x-1 : 0; i<right; ++i)
            if (mask[j*pitch+i]) return 1;
    return 0;
}

// Run only when the base texture is uploaded. Join equal horizontal
// runs in adjacent rows. Never draw a partially constructed mesh.
static inline void cockpit_mesh_build(CockpitMesh *m, const uint8_t *mask, int pitch, int tile)
{
    m->quads=-1;
    m->run_count=m->skipped=0;
    if (!mask || pitch<640 || (tile!=16 && tile!=32)) return;
    unsigned n=0;
    for (int y=0; y<480; y+=tile) {
        int left=-1;
        for (int x=0; x<=640; x+=tile) {
            if (x<640 && panel_tile_visible(mask,pitch,x,y,tile)) {
                if (left<0) left=x;
                continue;
            }
            if (x<640) m->skipped+=tile*tile;
            if (left<0) continue;
            unsigned i=0;
            while (i<n && (m->runs[i].bottom!=y || m->runs[i].x!=left || m->runs[i].right!=x)) ++i;
            if (i<n) m->runs[i].bottom=y+tile;
            else {
                if (n==PANEL_RUNS) return;
                m->runs[n++]=(PanelRun){left,y,x,y+tile};
            }
            left=-1;
        }
    }
    // A nearly solid view is cheaper as the original strip.
    if (m->skipped>=640*480/8) m->run_count=n;
}

// Clip to a non-overlapping piece of the original base. The UV origin
// always stays at the upper left of the complete texture.
static inline void cockpit_mesh_add(CockpitMesh *m, int x, int y, int right, int bottom,
                                    float scale, float bias)
{
    if (m->quads<0) return;
    for (unsigned i=0; i<m->run_count; ++i) {
        PanelRun r=m->runs[i];
        if (r.x<x) r.x=x;
        if (r.y<y) r.y=y;
        if (r.right>right) r.right=right;
        if (r.bottom>bottom) r.bottom=bottom;
        if (r.x>=r.right || r.y>=r.bottom) continue;
        if (m->quads==PANEL_QUADS) { m->quads=-1; return; }
        int q=m->quads++, base=q*4;
        for (int j=0; j<4; ++j) {
            int u=(j&1) ? r.right : r.x, v=(j&2) ? r.bottom : r.y;
            m->vertices[base+j]=(PanelVertex){u*scale,v*scale,0,1,(u+bias)/640.f,(v+bias)/480.f};
        }
        static const uint8_t corners[]={0,1,2,2,1,3};
        for (int j=0; j<6; ++j) m->indices[q*6+j]=base+corners[j];
    }
}

static inline void cockpit_mesh_draw(const CockpitMesh *m, GLuint texture, int premultiplied)
{
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_ALPHA_TEST);
    glDisableClientState(GL_COLOR_ARRAY);
    glEnable(GL_BLEND);
    glBlendFunc(premultiplied ? GL_ONE : GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(4,GL_FLOAT,sizeof(PanelVertex),m->vertices);
    glTexCoordPointer(2,GL_FLOAT,sizeof(PanelVertex),&m->vertices[0].u);
    glDrawElements(GL_TRIANGLES,6*m->quads,GL_UNSIGNED_SHORT,m->indices);
}
