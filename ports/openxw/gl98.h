#pragma once
#include <aeron/render.h>

extern unsigned gl98_stars;
int gl98_draw_stars(AeronRenderTarget *rt, const AeronPixelLayerDesc *l, const float rgb[3]);
enum { GL98_NORMAL, GL98_UI_CHANGED, GL98_UI_IDLE };
int gl98_finish_ui(void);
int gl98_layer(const AeronPixelLayerDesc *layer);
void gl98_shutdown(void);
#ifdef XW_CAPTURE
int capture_init(void);
int capture_resize(int width, int height);
int capture_present(unsigned triangles, int indexed);
void capture_shutdown(void);
#endif
unsigned gl98_take_triangles(void);
int gl98_take_indexed(void);
extern uint64_t gl98_times[5];
extern unsigned gl98_pixels, gl98_updates, gl98_cockpits;
void gl98_set_asset_filter(int enabled);
void gl98_panel(const uint8_t *image, const AeronPaletteEntry *colors, const uint8_t *arrow, int x, int y);
extern unsigned gl98_room_uploads, gl98_room_draws, gl98_cursor_moves;
#ifdef XW_CAPTURE
extern unsigned gl98_panel_uploads, gl98_pointer_uploads;
#endif

// Coordinates exposed to Landru and DirectDraw remain 640x480.
extern int gl98_modern;
enum { GL98_MIP_PINEDRA, GL98_MIP_FAST, GL98_MIP_SMOOTH, GL98_MIP_COUNT };
extern int gl98_mipmaps;
extern int gl98_width, gl98_height;
extern float gl98_scale;
int gl98_resize(int height);
void gl98_set_modern(int enabled);
int dos_hd_draw(const AeronPixelLayerDesc *layer, uint32_t *scratch, unsigned *triangles);
void gl98_dos_upload(const uint32_t *data, int x, int y, int w, int h);
void gl98_dos_dense(const uint32_t *data, AeronRectI rect);
void gl98_dos_panel(AeronRectI rect);
void dos_hd_classic(void);
void dos_visibility_report(void);
void gl98_begin_sky(AeronRenderTarget *rt);
