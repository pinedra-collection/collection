/* vl_backend.h - What glide_common.c needs from a backend, and the platform's calls that win.c's main
 * loop makes. glide_gl.c implements it: an SDL2 window and fixed-function OpenGL 1.x (the ports'
 * runtime). The port was checked with a second backend of the same interface, headless, which counted
 * what was drawn over thousands of frames under AddressSanitizer; it is not part of the recipe. */
#ifndef VL_BACKEND_H
#define VL_BACKEND_H

#include <stdint.h>
#include <stdio.h>

/* Frame pacing. The original ran at swap interval 3 on a 75 Hz mode: 25 fps,
 * and its cell code changes colours, speeds and birth chances per frame, so
 * the port runs one simulation step and one rendered frame every 40 ms. */
#define VL_FRAME_MS 40
#define VL_FRAME_DT 0.04f

/* A vertex after conversion: virtual-screen pixels (y up, 0..800 x 0..600),
 * texture coordinates normalised to 0..1, colour clamped to 0..255. */
typedef struct {
    float x, y;
    float s, t;
    uint8_t r, g, b, a;
} VLVert;

/* Render state the shim derives from the Glide calls. */
typedef struct {
    int textured;       /* texture * iterated colour (else iterated colour only) */
    int tex;            /* texture id from guTexAllocateMemory, -1 none */
    int blend_src;      /* GR_BLEND_* */
    int blend_dst;      /* GR_BLEND_* */
} VLState;

/* backend: rendering */
void be_window_size(int w, int h);                /* the window be_open makes (-s WxH); 0 x 0: the desktop's */
int  be_open(void);                               /* window + context; 0 on failure */
void be_close(void);
void be_set_state(const VLState *st);             /* flush, then apply */
void be_triangle(const VLVert *a, const VLVert *b, const VLVert *c);
void be_clear(uint8_t r, uint8_t g, uint8_t b);
void be_color_mask(int rgb, int alpha);
void be_swap(void);
/* Upload one mip chain as RGBA8888. levels[0] is the largest (w x h);
 * each next level halves, never below 1. */
void be_tex_upload(int id, int w, int h, int nlevels, uint8_t *const levels[]);
void be_tex_free(int id);

/* backend: platform */
uint32_t plat_ticks_ms(void);
void plat_delay(uint32_t ms);
int  plat_should_quit(void);                      /* polls input */
void plat_report(long frames, FILE *out);         /* end-of-run report */

/* glide_common.c: statistics both backends can print */
typedef struct {
    long frames;
    long polygons, triangles, lines;
    long tris_this_frame, tris_max_frame;
    long lines_skipped_behind;     /* an end with 1/w <= 0: behind the camera */
    long lines_skipped_short;      /* zero length */
    long nonfinite;                /* NaN or inf in a vertex field */
    long xy_out_of_range;          /* polygon vertex outside the 800x600 screen (+2 px) */
    long line_xy_offscreen;        /* line end outside the screen (allowed, GL clips) */
    long colour_clamped;           /* r/g/b/a outside 0..255 */
    long st_out_of_range;          /* s or t outside -1..257 */
    long tex_bind_without_texture; /* textured draw with no texture bound */
} VLStats;

extern VLStats vl_stats;
void vl_stats_print(FILE *out);

/* Converts a texture's levels from Glide format to RGBA8888 (glide_common.c).
 * Returns 0 for a format it can't convert. */
int vl_texels_to_rgba(int format, const void *src, int npixels, uint8_t *dst);
int vl_texel_bytes(int format);

#endif
