#pragma once
#include <stdint.h>

// Conservative visibility for the 640x480 DX5 view. At the smallest
// output scale a point can move one pixel through projection rounding,
// then cover four more with a halo. Include a texel for linear filtering.
enum { CELL = 8, GUARD = 6, COLS = 640/CELL };
typedef struct { uint8_t opaque[480/CELL][COLS]; } Aperture;

static inline void aperture_build(Aperture *grid, const uint8_t *coverage)
{
    for (int y=0;y<480;y+=CELL) for (int x=0;x<640;x+=CELL) {
        int opaque=1;
        for (int j=y ? y-GUARD : 0; j<480 && j<y+CELL+GUARD && opaque; ++j)
            for (int i=x ? x-GUARD : 0; i<640 && i<x+CELL+GUARD; ++i)
                if (coverage[j*640+i]!=255) { opaque=0; break; }
        grid->opaque[y/CELL][x/CELL]=opaque;
    }
}

static inline int aperture_hidden(const Aperture *grid, int x, int y)
{
    return grid && (unsigned)x<640 && (unsigned)y<480 && grid->opaque[y/CELL][x/CELL];
}
