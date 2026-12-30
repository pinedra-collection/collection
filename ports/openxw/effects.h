#pragma once
#include <stdint.h>

enum { FX_SMOOTH, FX_EXHAUST, FX_LIGHTS, FX_SPECULAR, FX_STARS, FX_HYPER, FX_LASERS, FX_COUNT };
extern unsigned fx_mask;
#ifdef XW_CAPTURE
extern unsigned fx_lasers_drawn;
#endif
int fx_enabled(int effect);
void fx_smooth(uint32_t *pixels,int width,int height);
void fx_sky(void);
void fx_star(float x,float y,unsigned brightness);
void fx_exhaust(float x,float y,float depth,float radius,int material);
void fx_draw_lasers(int dos);
void fx_shutdown(void);
void fx_draw_glows(int dos);
void fx_shade(float const *a,float const *b,float const *c,uint8_t *ca,uint8_t *cb,uint8_t *cc,int dos);
