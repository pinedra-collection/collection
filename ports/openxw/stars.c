// DirectDraw synchronizes both copies on clear, then the original game
// locks the back buffer just to plot stars. Keep the CPU writes for reads
// and submit their coordinates instead of uploading the 640x480 surface.
#include "gl98.h"
#include "hud.h"
#include "effects.h"
#include "compat/internal.h"
#include "xw/render/flight_starfield.h"
#include "xw/render/flight_view.h"
#include "xw/render/renderer.h"
#include "xw_runtime/platform/classic_surfaces.h"
#include "star_batch.h"
#ifdef XW_CAPTURE
#include <stdio.h>
#endif

// The target (and therefore the scale) is selected only at unlock.
static struct { float x,y; unsigned color,id; } accepted[STAR_POINTS];
static StarBatch sky;
static unsigned count;
static const Aperture *grid;
static AeronRenderTarget *destination;
static AeronPixelFrameView source;
unsigned gl98_stars;

void __real_FlightStarfield_Render(void);
void __wrap_FlightStarfield_Render(void)
{
    destination = NULL;
    count = 0;
    DDrawSurfaceShim *s = (DDrawSurfaceShim *)g_flightBackBuffer;
    if (g_useHardware3D && g_surfaceLockCount == 1 && g_flightVpWidth &&
        XwDisplay_RenderSurface() == XW_RENDER_SURFACE_BACK && s &&
        s->kind == DDSHIM_RENDER_TARGET && !s->cpu_dirty && !s->gpu_dirty &&
        (s->format == AERON_PIXEL_FORMAT_RGB565 || s->format == AERON_PIXEL_FORMAT_RGB555) &&
        AeronSurface_GetFrameView(s->cpu, &source) && source.pixels == g_flightSwFramebufferBase)
        destination = s->rt;
    grid = destination && gl98_modern ? gl98_aperture() : NULL;
    __real_FlightStarfield_Render();
}

void gl98_star(int x, int y, float px, float py, unsigned color, unsigned id)
{
    if (!destination || aperture_hidden(grid,x,y)) return;
    if (count == STAR_POINTS) {
        destination = NULL;
        return;
    }
    // Classic retains the original truncated coordinates.
    accepted[count].x = gl98_modern ? px : x;
    accepted[count].y = gl98_modern ? py : y;
    accepted[count].color = color;
    accepted[count++].id = id;
}

int gl98_draw_stars(AeronRenderTarget *rt, const AeronPixelLayerDesc *l, const float rgb[3])
{
    if (!destination || rt != destination) return 0;
    destination = NULL;
    // Exactly one unlock must have occurred. Other CPU writers, partial
    // blits or a changed surface all use the ordinary full writeback.
    const AeronPixelFrameView *f = &l->frame;
    if (f->pixels != source.pixels || f->generation != (uint32_t)(source.generation + 1) ||
        f->width != source.width || f->height != source.height || f->format != source.format ||
        l->logical_rect.x || l->logical_rect.y || l->blend_mode != AERON_LAYER_BLEND_OPAQUE ||
        l->color_key_enabled || l->coverage) return 0;
    // Flight clears the next buffer before swapping. Repeat that clear
    // here so a discarded frame also starts with the original sky color.
    gl98_begin_sky(rt);
    glClearColor(rgb[0], rgb[1], rgb[2], 1);
    glClear(GL_COLOR_BUFFER_BIT);
    if (gl98_modern) fx_sky();
    stars_reset(&sky);
    int glow = gl98_modern && fx_enabled(FX_STARS);
    int rgb565 = source.format == AERON_PIXEL_FORMAT_RGB565;
    for (unsigned i=0; i<count; ++i)
        stars_add(&sky,accepted[i].x,accepted[i].y,gl98_scale,
                  accepted[i].color,rgb565,accepted[i].id,glow);
#ifdef XW_CAPTURE
    if (sky.halos.count) fprintf(stderr,"FX stars %u\n",sky.halos.count);
#endif
    stars_draw(&sky);
    gl98_stars += sky.count;
    return 1;
}
