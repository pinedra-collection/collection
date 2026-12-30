#pragma once
#include <stdint.h>

typedef struct { int x, y, right, bottom; } HudRect;
enum { HUD_MAX_RECTS = 64 };
extern HudRect hud_rects[HUD_MAX_RECTS];
extern unsigned hud_count, hud_revision, hud_speed_glyphs;
void hud_reset(void);
#include "aperture.h"
const Aperture *gl98_aperture(void);
void hud_invalidate(void);
