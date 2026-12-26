// Aeron's DX5 shadow buffer is a tightly packed 16-bit SDL3 surface.
// Respect partial fills, clip rectangles and any format requiring a lock.
#include <SDL3/SDL.h>
#include <arm_neon.h>

bool __real_SDL_FillSurfaceRect(SDL_Surface *, const SDL_Rect *, Uint32);
bool __wrap_SDL_FillSurfaceRect(SDL_Surface *s, const SDL_Rect *rect, Uint32 color)
{
    SDL_Rect clip;
    if (!rect && s && s->pixels && s->w == 640 && s->h == 480 && s->pitch == 1280 &&
        (s->format == SDL_PIXELFORMAT_RGB565 || s->format == SDL_PIXELFORMAT_XRGB1555) &&
        !SDL_MUSTLOCK(s) && SDL_GetSurfaceClipRect(s, &clip) &&
        clip.w == s->w && clip.h == s->h) {
        uint16_t *dst = s->pixels;
        uint16x8_t value = vdupq_n_u16((uint16_t)color);
        for (int i = 0; i < 640 * 480; i += 32) {
            vst1q_u16(dst+i, value);
            vst1q_u16(dst+i+8, value);
            vst1q_u16(dst+i+16, value);
            vst1q_u16(dst+i+24, value);
        }
        return true;
    }
    return __real_SDL_FillSurfaceRect(s, rect, color);
}
