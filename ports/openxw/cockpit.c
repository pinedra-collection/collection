// The original composite locks the whole back buffer, reads it back and writes
// it back every frame. Decode the same cockpit spans as coverage for DirectDraw.
#include "xw/render/flight_view.h"
#include "xw/flight/fediskio.h"
#include "xw/flight/flight_display.h"
#include "xw/flight/hud/panel.h"
#include "xw_runtime/snapshot/render_capture.h"
#include <aeron/compat/host.h>
#include <string.h>
#include "hud.h"

static struct {
    unsigned revision;
    int w,h,x,y,vw,vh;
    const uint8_t *runs;
    Aperture grid;
} cached;

// Replay also replaces the mask outside the normal HUD view notification.
void __real_panel_copymaskdata(const uint8_t *, uint16_t, uint16_t, int16_t);
void __wrap_panel_copymaskdata(const uint8_t *data, uint16_t w, uint16_t h, int16_t mirror)
{
    hud_invalidate();
    __real_panel_copymaskdata(data,w,h,mirror);
}

static int current_mask(void)
{
    return g_flightAuxBuffer && cached.revision == hud_revision &&
        cached.w == g_surfaceWidth && cached.h == g_surfaceHeight &&
        cached.x == g_flightVpX && cached.y == g_flightVpY &&
        cached.vw == g_flightVpWidth && cached.vh == g_flightVpHeight &&
        cached.runs == (const uint8_t *)g_flightAuxBuffer + (uint16_t)g_viewportSpanMaskOffset;
}

const Aperture *gl98_aperture(void)
{
    if (g_surfaceWidth != 640 || g_surfaceHeight != 480 ||
        g_flightDisplayWidth != 640 || g_flightDisplayHeight != 480 ||
        !current_mask()) return NULL;
    return &cached.grid;
}

HRESULT __real_FlightView_CompositeMaskedSoftwareSurface(void);

HRESULT __wrap_FlightView_CompositeMaskedSoftwareSurface(void)
{
    static uint8_t coverage[640 * 480];
    int w = g_surfaceWidth, h = g_surfaceHeight;
    if (!g_flightAuxBuffer || w <= 0 || h <= 0 || w > 640 || h > 480 ||
        g_flightVpX > w || g_flightVpWidth > w - g_flightVpX ||
        g_flightVpY > h || g_flightVpHeight > h - g_flightVpY)
        return __real_FlightView_CompositeMaskedSoftwareSurface();

    if (!current_mask()) {
        if (cached.revision == hud_revision) hud_invalidate();
        cached.revision = hud_revision;
        cached.w = w;
        cached.h = h;
        cached.x = g_flightVpX;
        cached.y = g_flightVpY;
        cached.vw = g_flightVpWidth;
        cached.vh = g_flightVpHeight;
        cached.runs = (const uint8_t *)g_flightAuxBuffer + (uint16_t)g_viewportSpanMaskOffset;
        const uint8_t *mask = cached.runs;
        memset(coverage, 255, w * h);
        for (unsigned y = 0; y < g_flightVpHeight; ++y) {
            uint8_t *row = coverage + (g_flightVpY + y) * w + g_flightVpX;
            int flag = (int8_t)*mask++;
            for (int x = 0; x < g_flightVpWidth; flag = -flag) {
                int length = *mask++;
                if (!length) {
                    length = *mask++;
                    if (!length) length = *mask++ + FLIGHT_VIEW_MASK_LONG_BASE;
                    length += FLIGHT_VIEW_MASK_EXTENDED_BASE;
                }
                if (length > g_flightVpWidth - x) length = g_flightVpWidth - x;
                if (flag >= 0) memset(row + x, 0, length);
                x += length;
            }
        }
        if (w == 640 && h == 480) aperture_build(&cached.grid, coverage);
    }
    if (!AeronDx5_ComposeSurfaceOverRenderTarget(g_flightBackBuffer,
            (g_flightDisplayWidth - w) / 2, (g_flightDisplayHeight - h) / 2,
            g_flightOffscreenSurface, coverage, w))
        return __real_FlightView_CompositeMaskedSoftwareSurface();
    XwRenderCapture_CompleteHudComposite(1);
    return DX_DD_OK;
}
