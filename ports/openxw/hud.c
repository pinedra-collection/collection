// Listen to classic drawing commands while preserving the remaster's snapshot.
// Coordinates are in the offscreen cockpit surface, before its mask is applied.
#include "hud.h"
#include "xw/flight/flight_display.h"
#include "xw/flight/hud/festring.h"
#include "xw/flight/hud/panel.h"
#include "xw/render/rtsrgb.h"
#include "xw/render/rtsvga2.h"
#include "xw_runtime/snapshot/render_hud_internal.h"
#include "xw_runtime/platform/classic_surfaces.h"

HudRect hud_rects[HUD_MAX_RECTS];
unsigned hud_count, hud_revision, hud_speed_glyphs;
static int full;

void hud_reset(void)
{
    hud_count = 0;
    full = 0;
}

void hud_invalidate(void)
{
    ++hud_revision;
    full = 1;
    hud_count = 1;
    hud_rects[0] = (HudRect){0,0,640,480};
}

static void change(int x, int y, int w, int h)
{
    if (full || w <= 0 || h <= 0 || x >= 640 || y >= 480 || x+w <= 0 || y+h <= 0 ||
        XwDisplay_RenderSurface() != XW_RENDER_SURFACE_OFFSCREEN) return;
    HudRect r = { x < 0 ? 0 : x, y < 0 ? 0 : y, x+w > 640 ? 640 : x+w, y+h > 480 ? 480 : y+h };
    // Merge adjacent glyphs into strings and consecutive rows into one update.
    for (unsigned i = 0; i < hud_count; ) {
        HudRect a = hud_rects[i];
        if (a.right < r.x || r.right < a.x || a.bottom < r.y || r.bottom < a.y) {
            ++i;
            continue;
        }
        if (a.x < r.x) r.x = a.x;
        if (a.y < r.y) r.y = a.y;
        if (a.right > r.right) r.right = a.right;
        if (a.bottom > r.bottom) r.bottom = a.bottom;
        hud_rects[i] = hud_rects[--hud_count];
    }
    if (hud_count == HUD_MAX_RECTS) hud_invalidate();
    else hud_rects[hud_count++] = r;
}

void __real_XwHud_View(unsigned, const char *, XwSnapRect, bool);
void __wrap_XwHud_View(unsigned view, const char *base, XwSnapRect aperture, bool mirror)
{
    hud_invalidate();
    __real_XwHud_View(view, base, aperture, mirror);
}

void __real_XwHud_Glyph(unsigned, unsigned, unsigned);
void __wrap_XwHud_Glyph(unsigned ch, unsigned w, unsigned h)
{
    // panel_updatespeed already calls panelrts_outnum only on a value change.
    // Use the font renderer's actual cursor, advance and shadow for each glyph.
    change(g_flightCursorX, g_flightCursorY, w + !!g_flightTextShadowEnabled, h);
    if (XwHud_Pane() == XW_SNAP_PANE_SPEED) ++hud_speed_glyphs;
    __real_XwHud_Glyph(ch, w, h);
}

void __real_XwHud_Fill(int, int, int, int);
void __wrap_XwHud_Fill(int x, int y, int right, int bottom)
{
    change(x, y, right-x, bottom-y);
    __real_XwHud_Fill(x, y, right, bottom);
}

void __real_XwHud_Sprite(const uint8_t *, int, int, int, int);
void __wrap_XwHud_Sprite(const uint8_t *src, int x, int y, int key, int mirror)
{
    __real_XwHud_Sprite(src, x, y, key, mirror);
    if (full || XwDisplay_RenderSurface() != XW_RENDER_SURFACE_OFFSCREEN) return;
    XwHudState *s = XwHud_Working();
    const XwCockpitDefinition *def = s ? XwCockpitAssets_Definition(s->cockpit.definition) : NULL;
    if (def) {
        for (unsigned i = 0; i < PANEL_HUD_SPRITE_COUNT && i < XW_SNAP_PANEL_SPRITES; ++i) {
            if (g_hudPanelSpriteDataByIndex[i] != src) continue;
            XwCockpitPart part = def->parts[i];
            if (part.width && part.height) {
                change(mirror ? x-part.width+1 : x, y, part.width, part.height);
                return;
            }
        }
    }
    hud_invalidate();
}

void __real_rtsrgb_restoreboxRGB(const uint8_t *, uint16_t, uint16_t, uint16_t, uint16_t);
void __wrap_rtsrgb_restoreboxRGB(const uint8_t *buffer, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    change(x, y, w, h);
    __real_rtsrgb_restoreboxRGB(buffer, x, y, w, h);
}

void __real_rtsrgb_drawblipsRGB(XwRadarBlip *, int);
void __real_rtsrgb_removeblipsRGB(XwRadarBlip *, int);
void __wrap_rtsrgb_drawblipsRGB(XwRadarBlip *b, int n)
{
    for (int i = 0; i < n; ++i) change(b[i].x, b[i].y, 1, 1);
    __real_rtsrgb_drawblipsRGB(b, n);
}
void __wrap_rtsrgb_removeblipsRGB(XwRadarBlip *b, int n)
{
    for (int i = 0; i < n; ++i) change(b[i].x, b[i].y, 1, 1);
    __real_rtsrgb_removeblipsRGB(b, n);
}

void __real_XwHud_Marker(bool, bool, int, int, unsigned);
void __wrap_XwHud_Marker(bool cross, bool visible, int x, int y, unsigned color)
{
    static int prev_x[2], prev_y[2], shown[2];
    if (shown[cross]) change(prev_x[cross]-6, prev_y[cross]-6, 13, 13);
    if (visible) change(x-6, y-6, 13, 13);
    prev_x[cross] = x;
    prev_y[cross] = y;
    shown[cross] = visible;
    __real_XwHud_Marker(cross, visible, x, y, color);
}

// The throttle bar writes individual bytes in the 16-bit panel.
uint8_t __real_rtsvga2_drawdotVGA(uint16_t, uint16_t, uint8_t);
uint8_t __wrap_rtsvga2_drawdotVGA(uint16_t x, uint16_t y, uint8_t color)
{
    if (g_flightBytesPerPixel == 2) change(x/2, y, 1, 1);
    return __real_rtsvga2_drawdotVGA(x, y, color);
}
