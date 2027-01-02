// Fixed-function implementation of the Aeron calls used by classic DirectDraw and DX5.
// The engine still owns the execute-buffer interpreter, texture decoding and draw order.
#include "gl98.h"
#include "effects.h"
#include "hud.h"
#include "cockpit_mesh.h"
#include "io.h"
#include "xw_runtime/runtime/presentation.h"
#include <aeron/aeron.h>
#include <pinedra_gl.h>
#include <stdlib.h>
#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

struct AeronTexture {
    GLuint name, fbo, commands;
    int retained;
    int w, h, levels;
    int material;
    int cleared, modern_height, pending_clear; // Zero height denotes original-size targets.
    float clear_rgb[3];
    AeronTexture *next;
};
struct AeronRenderTarget { AeronTexture *color; };
struct AeronDepthTarget { GLuint name; int modern_height; };
struct AeronShader { AeronShaderStage stage; };
struct AeronSampler { AeronSamplerDesc desc; };
struct AeronGraphicsPipeline { AeronDepthStateDesc depth; int blend; };
struct AeronBuffer { const uint8_t *bytes; uint32_t size, used; };
struct AeronRenderPass { AeronTexture *color; const uint8_t *vertices; const uint16_t *indices; int material_dual; };
struct AeronCommandBuffer { AeronRenderPass pass; };

// D3DTexture_Release frees the handle but leaves the device's texture alive.
static AeronTexture *textures;
static unsigned triangles;
static void *scaled_vertices;
static size_t scaled_bytes;
uint64_t gl98_times[5];
static GLuint stream[2], vga, dos_overlay, dos_dense;
static GLenum asset_filter = GL_LINEAR;
static int new_vga;
int gl98_take_indexed(void)
{
    int changed = new_vga;
    new_vga = 0;
    return changed;
}
static int sw[2], sh[2];
static uint32_t pixels[1440 * 1080];
int gl98_width, gl98_height;
int gl98_modern = 1;
int gl98_mipmaps = GL98_MIP_FAST;
float gl98_scale;

void gl98_set_modern(int enabled)
{
    if (!enabled && gl98_modern) dos_hd_classic();
    gl98_modern = enabled;
    fprintf(stderr, "OpenXW: renderer %s, output %dx%d\n", enabled ? "Modern" : "Classic",gl98_width,gl98_height);
}

static int physical(int n) { return (int)(n*gl98_scale+.5f); }


void Aeron_RequestFatalRendererError(const char *where)
{
    Aeron_RequestFatalError("Pinedra GL", where);
}

static void finish_frame(void);
unsigned gl98_take_triangles(void)
{
    finish_frame();
    unsigned n = triangles;
    triangles = 0;
    return n;
}

// A normal Modern flight frame completely replaces the window. Submit
// directly, retaining the commands to repeat it during pauses or UI ticks.
static AeronTexture *direct;
static void finish_frame(void)
{
    if (!direct) return;
    fx_draw_glows(0);
    fx_draw_lasers(0);
    glEndList();
    direct->retained = 1;
    direct = NULL;
}

static void target(AeronTexture *t)
{
    if (direct && t != direct) finish_frame();
    // Keep framebuffer and origin out of the list. Replaying into a
    // DirectDraw texture needs the opposite origin to the actual display.
    if (!direct) {
        glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, t ? t->fbo : 0);
        // Paused DirectDraw frames retain their original pixel coordinates
        // until their next clear. Scale their texture to the new window.
        int height = t ? t->modern_height : gl98_height;
        gl98_scale = height ? height/480.f : 1.f;
        glViewport(0, 0, t ? physical(t->w) : gl98_width, t ? physical(t->h) : gl98_height);
        glEnable(GL_WINDOW_VERTICES_PND);
        glWindowOriginPND(t ? GL_LOWER_LEFT : GL_UPPER_LEFT);
    }
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
}

static void prepare_clear(AeronTexture *color);

void gl98_begin_sky(AeronRenderTarget *rt)
{
    AeronTexture *t = rt->color;
    finish_frame();
    prepare_clear(t);
    if (t->modern_height && !t->commands) t->commands = glGenLists(1);
    if (!t->modern_height || !t->commands) {
        target(t);
        return;
    }
    target(NULL);
    direct = t;
    glNewList(t->commands, GL_COMPILE_AND_EXECUTE);
}

// DirectDraw clears the next back buffer just before presenting the front.
// Do not start a GPU frame for that clear. The star pass clears again.
// A CPU lock, copy or partial update may instead need a real texture.
static void materialize(AeronTexture *t)
{
    if (t->pending_clear) {
        target(t);
        glClearColor(t->clear_rgb[0], t->clear_rgb[1], t->clear_rgb[2], 1);
        glClear(GL_COLOR_BUFFER_BIT);
        t->pending_clear = 0;
    } else if (t->retained) {
        target(t);
        glCallList(t->commands);
        t->retained = 0;
    }
}

static void params(GLenum min, GLenum mag, GLenum wrap)
{
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
}

static void textured_quad(GLuint name, AeronRectI r, AeronLayerBlendMode blend, float bias)
{
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_ALPHA_TEST);
    glDisableClientState(GL_COLOR_ARRAY);
    if (blend == AERON_LAYER_BLEND_OPAQUE) glDisable(GL_BLEND);
    else {
        glEnable(GL_BLEND);
        glBlendFunc(blend == AERON_LAYER_BLEND_PREMULTIPLIED ? GL_ONE : GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    glBindTexture(GL_TEXTURE_2D, name);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    float x = r.x*gl98_scale, y = r.y*gl98_scale;
    float x1 = (r.x+r.width)*gl98_scale, y1 = (r.y+r.height)*gl98_scale;
    float u=bias/r.width, t=bias/r.height;
    const float v[][6] = {{x,y,0,1,u,t}, {x1,y,0,1,1+u,t}, {x,y1,0,1,u,1+t}, {x1,y1,0,1,1+u,1+t}};
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(4, GL_FLOAT, sizeof v[0], v);
    glTexCoordPointer(2, GL_FLOAT, sizeof v[0], &v[0][4]);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

static void quad(GLuint name, AeronRectI r, AeronLayerBlendMode blend)
{
    textured_quad(name,r,blend,0);
}

// At 3:2 magnification every third output sample lands exactly between
// texels. Different texture sizes can round that tie in opposite directions.
// Bias by the same small fraction of a source texel for every cockpit layer.
static void cockpit_quad(GLuint name, AeronRectI r, AeronLayerBlendMode blend)
{
    if (asset_filter == GL_LINEAR)
        quad(name, r, AERON_LAYER_BLEND_PREMULTIPLIED);
    else
        textured_quad(name,r,blend,gl98_scale==1.5f ? -1.f/16 : 0);
}

// Exact floor(v * 255 / 31) for every 5-bit value. For 6 bits the
// equivalent is 4*v + floor(v/21). Keep Pinedra's native BGRA row order.
static uint8x8_t expand5(uint16x8_t v)
{
    return vshrn_n_u16(vmulq_n_u16(v, 1053), 7);
}

static void cockpit_pixels(const AeronPixelLayerDesc *l)
{
    const AeronPixelFrameView *f = &l->frame;
    int w = f->width, six = f->format == AERON_PIXEL_FORMAT_RGB565;
    int pitch = l->coverage_pitch ? l->coverage_pitch : w;
    const uint16x8_t mask = vdupq_n_u16(31);
    for (int y = 0; y < f->height; ++y) {
        const uint16_t *row = (const uint16_t *)((const uint8_t *)f->pixels + y*f->pitch);
        for (int x = 0; x < w; x += 8) {
            uint16x8_t src = vld1q_u16(row + x);
            uint16x8_t g = vshrq_n_u16(src, 5);
            uint8x8x4_t dst;
            dst.val[0] = expand5(vandq_u16(src, mask));
            if (six) {
                g = vandq_u16(g, vdupq_n_u16(63));
                dst.val[1] = vmovn_u16(vaddq_u16(vshlq_n_u16(g, 2),
                                              vshrq_n_u16(vmulq_n_u16(g, 49), 10)));
                dst.val[2] = expand5(vshrq_n_u16(src, 11));
            } else {
                dst.val[1] = expand5(vandq_u16(g, mask));
                dst.val[2] = expand5(vandq_u16(vshrq_n_u16(src, 10), mask));
            }
            dst.val[3] = l->coverage ? vld1_u8(l->coverage + y*pitch + x) : vdup_n_u8(255);
            // The aperture has binary coverage. Zero its hidden RGB so
            // linear samples across the edge are premultiplied correctly.
            if (l->coverage && asset_filter == GL_LINEAR)
                for (int c=0;c<3;c++) dst.val[c]=vand_u8(dst.val[c],dst.val[3]);
            vst4_u8((uint8_t *)(pixels + y*w + x), dst);
        }
    }
}

// The Pinedra driver renames the entire backing image on glTexSubImage2D.
// Keep a fixed base and a few small patches, all sampled at 1:1. The cockpit
// mask is binary and constant for a view, so a patch can paint over the
// initial digits, including their background, without touching the 3D view.
typedef struct {
    GLuint texture;
    HudRect rect;
    int changed;
} Instrument;

static GLuint cockpit;
static CockpitMesh panel_mesh;
static Instrument instruments[HUD_MAX_RECTS];
static unsigned instrument_count;
static AeronPixelFormat last_format;
unsigned gl98_updates, gl98_cockpits, gl98_pixels;

static void clear_instruments(void)
{
    while (instrument_count) glDeleteTextures(1, &instruments[--instrument_count].texture);
}

// The members of the retained set never overlap. When a text field grows,
// repaint the union from the engine's current surface, including erased text.
static int add_instrument(HudRect r)
{
    GLuint texture = 0;
    for (unsigned i = 0; i < instrument_count; ) {
        Instrument *p = &instruments[i];
        HudRect a = p->rect;
        if (a.right <= r.x || r.right <= a.x || a.bottom <= r.y || r.bottom <= a.y) {
            ++i;
            continue;
        }
        if (a.x < r.x) r.x = a.x;
        if (a.y < r.y) r.y = a.y;
        if (a.right > r.right) r.right = a.right;
        if (a.bottom > r.bottom) r.bottom = a.bottom;
        if (!texture) texture = p->texture;
        else glDeleteTextures(1, &p->texture);
        *p = instruments[--instrument_count];
        i = 0;
    }
    if (instrument_count == HUD_MAX_RECTS) return 0;
    if (!texture) glGenTextures(1, &texture);
    instruments[instrument_count++] = (Instrument){texture, r, 1};
    return 1;
}

#ifdef XW_CAPTURE
static uint32_t expected[640*480];
#endif
static void upload_patch(const AeronPixelLayerDesc *l, GLuint texture, HudRect r)
{
    int w = r.right-r.x, h = r.bottom-r.y;
    AeronPixelLayerDesc part = *l;
    part.frame.pixels = (const uint8_t *)l->frame.pixels + r.y*l->frame.pitch + r.x*2;
    part.frame.width = w;
    part.frame.height = h;
    part.coverage_pitch = l->coverage_pitch ? l->coverage_pitch : 640;
    part.coverage = l->coverage + r.y*part.coverage_pitch + r.x;
    cockpit_pixels(&part);
#ifdef XW_CAPTURE
    // Validate the unfiltered instruments before altering the upload.
    for (int j = 0; j < h; ++j)
        memcpy(expected + (r.y+j)*640 + r.x, pixels + j*w, w*4);
#endif
    if(fx_enabled(FX_SMOOTH) && (asset_filter==GL_LINEAR || (w==640 && h==480))) fx_smooth(pixels,w,h);
    glBindTexture(GL_TEXTURE_2D, texture);
    params(asset_filter, asset_filter, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_BGRA, GL_UNSIGNED_BYTE, pixels);
    ++gl98_updates;
    gl98_pixels += w*h;
}

static void draw_cockpit(const AeronPixelLayerDesc *l)
{
    uint64_t stamp = Aeron_NowUs();
    ++gl98_cockpits;
    static int smoothed;
    static GLenum previous_filter;
    int linear = asset_filter == GL_LINEAR;
    // Keep patch edges on whole output pixels at 9:8, 5:4, 3:2 and 9:4.
    int rows = gl98_height==540 ? 8 : gl98_height==600 || gl98_height==1080 ? 4 : 2;
    int reset = !cockpit || previous_filter != asset_filter || last_format != l->frame.format || smoothed!=fx_enabled(FX_SMOOTH);
    static float previous_scale;
    static int previous_modern;
    reset |= previous_scale!=gl98_scale || previous_modern!=gl98_modern;
    previous_scale=gl98_scale;
    previous_modern=gl98_modern;
    previous_filter = asset_filter;
    smoothed=fx_enabled(FX_SMOOTH);
#ifdef XW_CAPTURE
    if (getenv("XW_FULL_COCKPIT")) reset=1;
#endif
    for (unsigned i = 0; !reset && i < hud_count; ++i) {
        HudRect r = hud_rects[i];
        // A changed texel affects samples on both sides of the dirty edge.
        if (linear) {
            if (r.x) --r.x;
            if (r.y) --r.y;
            if (r.right < 640) ++r.right;
            if (r.bottom < 480) ++r.bottom;
        }
        r.x &= ~7;
        r.right = (r.right+7) & ~7;
        r.y &= -rows;
        r.bottom = (r.bottom+rows-1) & -rows;
        if ((r.right-r.x) * (r.bottom-r.y) == 640*480 || !add_instrument(r)) reset = 1;
    }
    if (reset) {
        if (!cockpit) glGenTextures(1, &cockpit);
        clear_instruments();
        last_format = l->frame.format;
        upload_patch(l, cockpit, (HudRect){0,0,640,480});
        cockpit_mesh_build(&panel_mesh,gl98_modern ? l->coverage : NULL,
                           l->coverage_pitch ? l->coverage_pitch : 640,16);
        if (panel_mesh.run_count) {
            panel_mesh.quads=0;
            float bias = !linear && gl98_scale==1.5f ? -1.f/16 : 0;
            cockpit_mesh_add(&panel_mesh,0,0,640,480,gl98_scale,bias);
        }
#ifdef XW_CAPTURE
        if (getenv("XW_FULL_COCKPIT")) panel_mesh.quads=-1;
#endif
    }
    hud_reset();
    if (panel_mesh.quads>0 && !l->logical_rect.x && !l->logical_rect.y)
        cockpit_mesh_draw(&panel_mesh,cockpit,linear);
    else
        cockpit_quad(cockpit, l->logical_rect, l->blend_mode);
    for (unsigned i = 0; i < instrument_count; ++i) {
        Instrument *p = &instruments[i];
        HudRect r = p->rect;
        if (linear) {
            // Sample real neighbors at all four edges, but draw only the
            // inner rectangle. Preserve NEON width and whole output pixels.
            int x = l->logical_rect.x+r.x, y = l->logical_rect.y+r.y;
            int w = r.right-r.x, h = r.bottom-r.y;
            glEnable(GL_SCISSOR_TEST);
            glScissor(physical(x), direct ? gl98_height-physical(y+h) : physical(y),
                      physical(x+w)-physical(x), physical(y+h)-physical(y));
            if (r.x) r.x-=8;
            if (r.y) r.y-=rows;
            if (r.right<640) r.right+=8;
            if (r.bottom<480) r.bottom+=rows;
        }
        if (p->changed) {
            upload_patch(l, p->texture, r);
            p->changed = 0;
        }
        cockpit_quad(p->texture, (AeronRectI){l->logical_rect.x+r.x, l->logical_rect.y+r.y,
            r.right-r.x, r.bottom-r.y}, l->blend_mode);
    }
    if (linear) glDisable(GL_SCISSOR_TEST);
    gl98_times[4] += Aeron_NowUs() - stamp;
#ifdef XW_CAPTURE
    // Test only. The board does no image comparison.
    cockpit_pixels(l);
    for (int i = 0; i < 640*480; ++i) {
        if (expected[i] != pixels[i] && ((expected[i] | pixels[i]) >> 24)) {
            fprintf(stderr, "Missing cockpit event frame %u at %d,%d: %08x vs %08x\n",
                    gl98_cockpits, i%640, i/640, expected[i], pixels[i]);
            exit(1);
        }
    }
#endif
}

void gl98_dos_upload(const uint32_t *data, int x, int y, int w, int h)
{
    if (!dos_overlay) glGenTextures(1,&dos_overlay);
    glBindTexture(GL_TEXTURE_2D,dos_overlay);
    if (w==320 && h==200) {
        params(asset_filter,asset_filter,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
    } else {
        glTexSubImage2D(GL_TEXTURE_2D,0,x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data);
    }
    ++gl98_updates;
    gl98_pixels+=w*h;
}

void gl98_dos_dense(const uint32_t *data, AeronRectI rect)
{
    if (!dos_dense) glGenTextures(1,&dos_dense);
    glBindTexture(GL_TEXTURE_2D,dos_dense);
    params(GL_NEAREST,GL_NEAREST,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,320,200,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
    quad(dos_dense,rect,AERON_LAYER_BLEND_ALPHA);
}

void gl98_dos_panel(AeronRectI rect)
{
    quad(dos_overlay,rect,AERON_LAYER_BLEND_PREMULTIPLIED);
}

static int layer(const AeronPixelLayerDesc *l)
{
    const AeronPixelFrameView *f = &l->frame;
    int w = f->width, h = f->height;
    if (!f->pixels || w < 1 || h < 1 || w > 640 || h > 480) return 0;
    // Send original VGA indices and a palette, without expanding 64k pixels
    // on the ARM CPU. Reuse an unchanged published image across refreshes.
    if (f->format == AERON_PIXEL_FORMAT_INDEX8 && f->palette && w == 320 && h == 200 &&
        f->pitch == w && !l->coverage && !l->color_key_enabled && l->blend_mode == AERON_LAYER_BLEND_OPAQUE) {
        static const void *previous;
        static uint64_t generation;
        unsigned faces;
        int dos=dos_hd_draw(l,pixels,&faces);
        if (dos) {
#ifdef XW_CAPTURE
            // Capture scripts address displayed frames including repeats.
            fprintf(stderr,"Modern DOS: %u triangles at %dx%d\n",faces,gl98_width,gl98_height);
            new_vga=1;
#else
            if (dos==2) {
                new_vga=1;
                triangles+=faces;
            }
#endif
            return 1;
        }
        if (!vga) glGenTextures(1, &vga);
        if (!f->generation || f->generation != generation || previous != f->pixels) {
            glBindTexture(GL_TEXTURE_2D, vga);
            params(asset_filter, asset_filter, GL_CLAMP_TO_EDGE);
            glColorTableEXT(GL_TEXTURE_2D, GL_RGBA, 256, GL_RGBA, GL_UNSIGNED_BYTE, f->palette);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_COLOR_INDEX8_EXT, w, h, 0, GL_COLOR_INDEX, GL_UNSIGNED_BYTE, f->pixels);
            previous = f->pixels;
            generation = f->generation;
            new_vga = 1;
        }
        quad(vga, l->logical_rect, l->blend_mode);
        return 1;
    }
    if (w == 640 && h == 480 && l->logical_rect.width == w && l->logical_rect.height == h &&
        l->coverage && !l->color_key_enabled && l->blend_mode == AERON_LAYER_BLEND_ALPHA &&
        (f->format == AERON_PIXEL_FORMAT_RGB555 || f->format == AERON_PIXEL_FORMAT_RGB565)) {
        fx_draw_lasers(0);
        draw_cockpit(l);
        return 1;
    }
    int slot = w < 128 && h < 128;
    if (!stream[slot]) glGenTextures(1, &stream[slot]);
    glBindTexture(GL_TEXTURE_2D, stream[slot]);
    if (sw[slot] != w || sh[slot] != h) {
        sw[slot] = w;
        sh[slot] = h;
        params(GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    }
    uint64_t stamp = Aeron_NowUs();
    int native = !(w & 7) && !l->color_key_enabled &&
        (f->format == AERON_PIXEL_FORMAT_RGB565 || f->format == AERON_PIXEL_FORMAT_RGB555);
    if (native) {
        cockpit_pixels(l);
    } else {
        uint32_t palette[256];
        if (f->format == AERON_PIXEL_FORMAT_INDEX8) {
            if (!f->palette) return 0;
            for (int i = 0; i < 256; i++) {
                AeronPaletteEntry p = f->palette[i];
                palette[i] = 0xff000000u | p.r | (p.g << 8) | (p.b << 16);
            }
        }
        for (int y = 0; y < h; ++y) {
            const uint8_t *row = (const uint8_t *)f->pixels + y * f->pitch;
            uint32_t *out = pixels + y*w;
            for (int x = 0; x < w; ++x) {
                uint32_t raw, rgba;
                if (f->format == AERON_PIXEL_FORMAT_INDEX8) {
                    raw = row[x];
                    rgba = palette[raw];
                } else if (f->format == AERON_PIXEL_FORMAT_RGB565 || f->format == AERON_PIXEL_FORMAT_RGB555) {
                    int six = f->format == AERON_PIXEL_FORMAT_RGB565;
                    raw = ((const uint16_t *)row)[x];
                    unsigned r = (raw >> (10+six)) & 31, g = (raw >> 5) & (six ? 63 : 31), b = raw & 31;
                    rgba = 0xff000000u | (r*255/31) | ((g*255/(six ? 63 : 31)) << 8) | ((b*255/31) << 16);
                } else if (f->format == AERON_PIXEL_FORMAT_RGBA8888) {
                    memcpy(&raw, row + x*4, 4);
                    rgba = raw;
                } else return 0;
                if (l->color_key_enabled && raw == l->color_key) rgba = 0;
                if (l->coverage) {
                    unsigned c = l->coverage[y * (l->coverage_pitch ? l->coverage_pitch : w) + x];
                    rgba = (rgba & 0xffffff) | ((((rgba >> 24) * c) / 255) << 24);
                }
                out[x] = rgba;
            }
        }
    }
    gl98_times[0] += Aeron_NowUs() - stamp;
    stamp = Aeron_NowUs();
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, native ? GL_BGRA : GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    gl98_times[1] += Aeron_NowUs() - stamp;
    quad(stream[slot], l->logical_rect, l->blend_mode);
    return 1;
}

// Room art and the software cursor are independently published by OpenXW.
// Keep their textures separate from DOS flight, even for the same VGA mode.
typedef struct {
    GLuint name;
    const void *pixels;
    uint32_t generation;
    int width, height;
} MenuTexture;
static MenuTexture room, pointer;
static GLuint settings_panel, settings_arrow;

// Defer the two quads until we know whether the pointer moved, disappeared
// or changed shape. Never queue another identical frame ahead of fresh input.
typedef struct {
    GLuint background, cursor;
    AeronRectI area, position;
} UiFrame;
static UiFrame ui, shown;
static int ui_dirty;
unsigned gl98_room_uploads, gl98_room_draws, gl98_cursor_moves;

// Called while closing settings, between swaps. No frame has been
// submitted yet, so the first resumed tick uses the new framebuffer.
int gl98_resize(int height)
{
    if(height==gl98_height) return 1;
    int width=height*4/3;
    finish_frame();
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,0);
#ifdef XW_CAPTURE
    if(!capture_resize(width,height)) return 0;
#else
    if(!io_resize(width,height)) return 0;
#endif
    // Rebuild projected DOS vertices and scale-dependent cockpit borders.
    if(gl98_modern) dos_hd_classic();
    clear_instruments();
    if(cockpit) { glDeleteTextures(1,&cockpit); cockpit=0; }
    gl98_width=width;
    gl98_height=height;
    target(NULL);
    ui_dirty=1;
    fprintf(stderr,"OpenXW: live output %dx%d\n",width,height);
    return 1;
}

int gl98_finish_ui(void)
{
    UiFrame frame=ui;
    ui=(UiFrame){0};
    int interactive=frame.background && (frame.background==settings_panel || frame.cursor);
    int moved=memcmp(&frame.position,&shown.position,sizeof frame.position)!=0;
    if (frame.cursor && frame.cursor==shown.cursor && moved) ++gl98_cursor_moves;
    int changed=ui_dirty || frame.background!=shown.background || frame.cursor!=shown.cursor ||
                memcmp(&frame.area,&shown.area,sizeof frame.area) || moved;
    ui_dirty=0;
    shown=frame;
    if (!frame.background && !frame.cursor) return GL98_NORMAL;
#ifndef XW_CAPTURE
    // Captures address individual ticks, even when the image repeats.
    if (interactive && !changed) return GL98_UI_IDLE;
#endif
    target(NULL);
    if (frame.background) quad(frame.background,frame.area,AERON_LAYER_BLEND_OPAQUE);
    if (frame.cursor) quad(frame.cursor,frame.position,AERON_LAYER_BLEND_PREMULTIPLIED);
    return !interactive ? GL98_NORMAL : changed ? GL98_UI_CHANGED : GL98_UI_IDLE;
}


// Called before GL startup (no textures yet) and on a live Video toggle.
// Change sampling on retained images without uploading their pixels again.
void gl98_set_asset_filter(int enabled)
{
    asset_filter = enabled ? GL_LINEAR : GL_NEAREST;
    ui_dirty=1;
    const GLuint names[] = {room.name, vga, dos_overlay};
    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
        if (!names[i]) continue;
        glBindTexture(GL_TEXTURE_2D, names[i]);
        params(asset_filter, asset_filter, GL_CLAMP_TO_EDGE);
    }
}

#ifdef XW_CAPTURE
unsigned gl98_panel_uploads, gl98_pointer_uploads;
#endif

static void indexed_image(int w, int h, const uint8_t *data, const AeronPaletteEntry *colors)
{
    glColorTableEXT(GL_TEXTURE_2D, GL_RGBA, 256, GL_RGBA, GL_UNSIGNED_BYTE, colors);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_COLOR_INDEX8_EXT, w, h, 0, GL_COLOR_INDEX, GL_UNSIGNED_BYTE, data);
}

static void menu_layer(MenuTexture *cache, const AeronPixelLayerDesc *l)
{
    const AeronPixelFrameView *f = &l->frame;
    if (!cache->name) {
        glGenTextures(1, &cache->name);
        glBindTexture(GL_TEXTURE_2D, cache->name);
        GLenum filter = cache == &room ? asset_filter : GL_NEAREST;
        params(filter, filter, GL_CLAMP_TO_EDGE);
    }
    if (!f->generation || cache->generation != f->generation || cache->pixels != f->pixels ||
        cache->width != f->width || cache->height != f->height) {
        glBindTexture(GL_TEXTURE_2D, cache->name);
        if (cache == &room)
            indexed_image(f->width, f->height, f->pixels, f->palette);
        else
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, f->width, f->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, f->pixels);
        ui_dirty=1;
        cache->pixels = f->pixels;
        cache->generation = f->generation;
        cache->width = f->width;
        cache->height = f->height;
        if (cache == &room) ++gl98_room_uploads;
#ifdef XW_CAPTURE
        else ++gl98_pointer_uploads;
#endif
    }
    if (cache == &room) {
        ui.background=cache->name;
        ui.area=l->logical_rect;
    } else {
        ui.cursor=cache->name;
        ui.position=l->logical_rect;
    }
}

int gl98_layer(const AeronPixelLayerDesc *l)
{
    const AeronPixelFrameView *f = &l->frame;
    if (f->pixels && !l->coverage && !l->color_key_enabled && XwPresentation_BaseSource() == XW_PRESENT_FRONTEND) {
        if (f->format == AERON_PIXEL_FORMAT_INDEX8 && f->palette && f->pitch == f->width &&
            ((f->width == 640 && f->height == 480) || (f->width == 320 && f->height == 200)) &&
            l->blend_mode == AERON_LAYER_BLEND_OPAQUE) {
            ++gl98_room_draws;
            menu_layer(&room, l);
            return 1;
        }
        if (f->format == AERON_PIXEL_FORMAT_RGBA8888 && f->pitch == f->width*4 &&
            l->blend_mode == AERON_LAYER_BLEND_PREMULTIPLIED && f->width > 0 && f->width < 128 &&
            f->height > 0 && f->height < 128) {
            menu_layer(&pointer, l);
            return 1;
        }
    }
    target(NULL);
    return layer(l);
}

AeronRenderSubmission Aeron_SubmitTextureLayer(const AeronTextureLayerDesc *l)
{
#ifdef XW_CAPTURE
    // Exercise both ways to recover the completed frame on a tick with
    // no new 3D commands, even when the test clock runs at a fixed 60 Hz.
    const char *test = getenv("XW_RETAIN_TEST");
    if (direct == l->texture && test) {
        finish_frame();
        if (!strcmp(test, "copy")) materialize(l->texture);
    }
#endif
    if (direct == l->texture) {
        finish_frame();
        return 1;
    }
    if (l->texture->retained && l->texture->modern_height==gl98_height) {
        target(NULL);
        glCallList(l->texture->commands);
        return 1;
    }
    materialize(l->texture);
    target(NULL);
    // Classic has already composited the cockpit at 640x480. Filter
    // only its final upscale, never the material samplers used for 3D.
    if (!l->texture->modern_height && l->texture->w == 640 && l->texture->h == 480) {
        glBindTexture(GL_TEXTURE_2D, l->texture->name);
        params(asset_filter, asset_filter, GL_CLAMP_TO_EDGE);
    }
    quad(l->texture->name, l->logical_rect, l->blend_mode);
    return 1;
}

int Aeron_ComposePixelLayerToRenderTarget(AeronRenderTarget *rt, const AeronPixelLayerDesc *l,
                                          int clear, const float rgba[4])
{
    if (clear) prepare_clear(rt->color);
    int background = rt->color->cleared;
    rt->color->cleared = 0;
#ifdef XW_CAPTURE
    if (getenv("XW_REFERENCE_SKY") && atoi(getenv("XW_REFERENCE_SKY"))) background = 0;
#endif
    if (!clear && background && gl98_draw_stars(rt, l, rt->color->clear_rgb)) {
        rt->color->pending_clear=0;
        return 1;
    }
    target(rt->color);
    if (clear) rt->color->pending_clear=0;
    else materialize(rt->color);
    if (clear) {
        glClearColor(rgba[0], rgba[1], rgba[2], rgba[3]);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    return layer(l);
}

AeronTexture *Aeron_CreateTexture(const AeronTextureDesc *d)
{
    AeronTexture *t = calloc(1, sizeof *t);
    if (!t) return NULL;
    glGenTextures(1, &t->name);
    t->w = d->width;
    t->h = d->height;
    t->levels = d->mip_count;
    t->next = textures;
    textures = t;
    return t;
}

void Aeron_DestroyTexture(AeronTexture *t)
{
    if (!t) return;
    AeronTexture **p = &textures;
    while (*p && *p != t) p = &(*p)->next;
    if (!*p) return;
    *p = t->next;
    if (direct==t) finish_frame();
    if (t->commands) glDeleteLists(t->commands,1);
    if (t->fbo) glDeleteFramebuffersEXT(1, &t->fbo);
    glDeleteTextures(1, &t->name);
    free(t);
}

void gl98_panel(const uint8_t *image, const AeronPaletteEntry *colors, const uint8_t *arrow, int x, int y)
{
    if (!settings_panel) {
        glGenTextures(1, &settings_panel);
        glBindTexture(GL_TEXTURE_2D, settings_panel);
        params(GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE);
    }
    if (image) {
        ui_dirty=1;
        glBindTexture(GL_TEXTURE_2D, settings_panel);
        indexed_image(640, 480, image, colors);
#ifdef XW_CAPTURE
        ++gl98_panel_uploads;
#endif
    }
    ui=(UiFrame){.background=settings_panel,.area={0,0,640,480}};
    if (!arrow) return;
    if (!settings_arrow) {
        glGenTextures(1, &settings_arrow);
        glBindTexture(GL_TEXTURE_2D, settings_arrow);
        params(GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE);
        indexed_image(12, 16, arrow, colors);
#ifdef XW_CAPTURE
        ++gl98_pointer_uploads;
#endif
    }
    ui.cursor=settings_arrow;
    ui.position=(AeronRectI){x,y,12,16};
}

void gl98_shutdown(void)
{
    fx_shutdown();
    free(scaled_vertices);
    scaled_vertices = NULL;
    scaled_bytes = 0;
    if (room.name) glDeleteTextures(1, &room.name);
    if (pointer.name) glDeleteTextures(1, &pointer.name);
    if (settings_arrow) glDeleteTextures(1, &settings_arrow);
    if (settings_panel) glDeleteTextures(1, &settings_panel);
    while (textures) Aeron_DestroyTexture(textures);
    clear_instruments();
    if (cockpit) glDeleteTextures(1, &cockpit);
    glDeleteTextures(2, stream);
    if (dos_dense) glDeleteTextures(1, &dos_dense);
    if (dos_overlay) glDeleteTextures(1, &dos_overlay);
    if (vga) glDeleteTextures(1, &vga);
}

#include "material_gl.h"

int Aeron_UploadTextureData(const AeronTextureUploadDesc *d)
{
    if (d->pixel_format != AERON_PIXEL_FORMAT_RGBA8888 || d->pitch != d->width*4 || d->x || d->y)
        return 0;
    material_upload(d);
    glBindTexture(GL_TEXTURE_2D, d->texture->name);
    glTexImage2D(GL_TEXTURE_2D, d->mip_level, GL_RGBA, d->width, d->height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, d->pixels);
    return 1;
}
int Aeron_UploadTextureBatchCmd(AeronCommandBuffer *cmd, const AeronTextureUploadDesc *u, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) if (!Aeron_UploadTextureData(&u[i])) return 0;
    return 1;
}

// Resize the physical render target at a clear, retaining DirectDraw's
// original dimensions for CPU locks, overlays, copies, and viewport math.
static void resize_color(AeronTexture *t)
{
    t->modern_height = gl98_modern && t->w == 640 && t->h == 480 ? gl98_height : 0;
    glBindTexture(GL_TEXTURE_2D, t->name);
    params(GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->modern_height ? gl98_width : t->w, t->modern_height ? gl98_height : t->h,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
#ifdef XW_CAPTURE
    fprintf(stderr, "OpenXW: Direct3D target %dx%d\n", t->modern_height ? gl98_width : t->w, t->modern_height ? gl98_height : t->h);
#endif
}

// Replace the storage only once the game starts a new frame. A replay
// of the previous frame may still need the old texture or command list.
static void prepare_clear(AeronTexture *color)
{
    if (color->w!=640 || color->h!=480 ||
        color->modern_height==(gl98_modern ? gl98_height : 0)) return;
    finish_frame();
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
    color->retained=0;
    resize_color(color);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, color->fbo);
    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, color->name, 0);
}

AeronRenderTarget *Aeron_CreateRenderTarget(const AeronRenderTargetDesc *d)
{
    AeronRenderTarget *rt = malloc(sizeof *rt);
    if (!rt) return NULL;
    AeronTexture *t = rt->color = Aeron_CreateTexture(&(AeronTextureDesc){
        .width=d->width, .height=d->height, .mip_count=1});
    if (!t) { free(rt); return NULL; }
    resize_color(t);
    glGenFramebuffersEXT(1, &t->fbo);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, t->fbo);
    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, t->name, 0);
    if (glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT) != GL_FRAMEBUFFER_COMPLETE_EXT) {
        Aeron_DestroyRenderTarget(rt);
        return NULL;
    }
    return rt;
}
AeronTexture *Aeron_RenderTargetGetTexture(AeronRenderTarget *rt) { return rt->color; }
void Aeron_DestroyRenderTarget(AeronRenderTarget *rt)
{
    if (rt) Aeron_DestroyTexture(rt->color);
    free(rt);
}

int Aeron_CopyTextureCmd(AeronCommandBuffer *cmd, const AeronTextureCopyDesc *d)
{
    if (d->width != d->source->w || d->height != d->source->h || !d->destination->fbo) return 0;
    finish_frame();
    materialize(d->source);
    d->destination->retained = d->destination->cleared = d->destination->pending_clear = 0;
    target(d->destination);
    quad(d->source->name, (AeronRectI){0, 0, d->width, d->height}, AERON_LAYER_BLEND_OPAQUE);
    return 1;
}

int Aeron_ReadRenderTargetPixels(AeronRenderTarget *rt, void *dst, int pitch, AeronPixelFormat format)
{
    int w = rt->color->w, h = rt->color->h;
    if (w > 640 || h > 480 || pitch < 2*w ||
        (format != AERON_PIXEL_FORMAT_RGB565 && format != AERON_PIXEL_FORMAT_RGB555)) return 0;
    finish_frame();
    materialize(rt->color);
    target(rt->color);
#ifdef XW_CAPTURE
    fprintf(stderr, "Readback %dx%d (triangles %u)\n", w, h, triangles);
#endif
    uint64_t stamp = Aeron_NowUs();
    glReadPixels(0, 0, physical(w), physical(h), GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    gl98_times[2] += Aeron_NowUs() - stamp;
    for (int y = 0; y < h; ++y) {
        uint16_t *out = (uint16_t *)((uint8_t *)dst + y*pitch);
        for (int x = 0; x < w; ++x) {
            unsigned c = pixels[physical(y)*physical(w)+physical(x)], r = (c & 255) >> 3, g = (c >> 8) & 255, b = (c >> 19) & 31;
            out[x] = format == AERON_PIXEL_FORMAT_RGB565 ? (r<<11) | ((g>>2)<<5) | b :
                                                           (r<<10) | ((g>>3)<<5) | b;
        }
    }
    return 1;
}

AeronDepthTarget *Aeron_CreateDepthTarget(const AeronDepthTargetDesc *d)
{
    AeronDepthTarget *z = malloc(sizeof *z);
    if (!z) return NULL;
    glGenRenderbuffersEXT(1, &z->name);
    glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, z->name);
    z->modern_height = gl98_modern && d->width == 640 && d->height == 480 ? gl98_height : 0;
    glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, 0x81A5 /* DEPTH_COMPONENT16 */,
                             z->modern_height ? gl98_width : d->width, z->modern_height ? gl98_height : d->height);
    return z;
}
void Aeron_DestroyDepthTarget(AeronDepthTarget *z)
{
    if (z) glDeleteRenderbuffersEXT(1, &z->name);
    free(z);
}
int Aeron_UploadDepthTargetD16RegionCmd(AeronCommandBuffer *cmd, AeronDepthTarget *z, int x, int y,
                                        int w, int h, const uint16_t *src, uint32_t size)
{
    // OpenXW uses depth clears only. Never silently accept a CPU depth transfer.
    fprintf(stderr, "Unsupported CPU depth upload %dx%d\n", w, h);
    return 0;
}

// DX5 issues one synchronous command buffer per segment. Vertex/index memory
// stays resident in D3DSceneSegment until after the last glDrawElements.
AeronCommandBuffer *Aeron_AcquireCommandBuffer(void)
{
    static AeronCommandBuffer cmd;
    cmd.pass = (AeronRenderPass){0};
    return &cmd;
}
int Aeron_SubmitCommandBuffer(AeronCommandBuffer *cmd) {
    uint64_t stamp = Aeron_NowUs();
    GLenum status = glGetError();
    gl98_times[3] += Aeron_NowUs() - stamp;
    return status == GL_NO_ERROR;
}
void Aeron_CancelCommandBuffer(AeronCommandBuffer *cmd) { cmd->pass = (AeronRenderPass){0}; }
AeronBuffer *Aeron_CreateBuffer(const AeronBufferDesc *d)
{
    AeronBuffer *b = calloc(1, sizeof *b);
    if (b) b->size = d->size;
    return b;
}
void Aeron_DestroyBuffer(AeronBuffer *b) { free(b); }
int Aeron_UploadBufferBatchCmd(AeronCommandBuffer *cmd, const AeronBufferUploadDesc *u, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        if (u[i].offset || u[i].size > u[i].buffer->size) return 0;
        u[i].buffer->bytes = u[i].data;
        u[i].buffer->used = u[i].size;
    }
    return 1;
}

AeronRenderPass *Aeron_BeginRenderPass(const AeronRenderPassDesc *d)
{
    if (!d->color_target) return NULL;
    AeronTexture *color = d->color_target->color;
    d->command_buffer->pass.color = color;
    if (d->clear_color && direct == color) finish_frame();
    if (d->clear_color) prepare_clear(color);
    if (d->clear_color && !d->depth_target && !d->clear_depth && !d->scissor.x && !d->scissor.y &&
        d->scissor.width==color->w && d->scissor.height==color->h && d->clear_color_rgba[3]==1) {
        memcpy(color->clear_rgb,d->clear_color_rgba,sizeof color->clear_rgb);
        color->retained=0;
        color->pending_clear=color->cleared=1;
        return &d->command_buffer->pass;
    }
    materialize(color);
    target(color);
    if (!direct && d->depth_target && d->depth_target->modern_height != color->modern_height) {
        d->depth_target->modern_height = color->modern_height;
        glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, d->depth_target->name);
        glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, 0x81A5, physical(color->w), physical(color->h));
    }
    if (!direct && d->depth_target)
        glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT,
                                     GL_RENDERBUFFER_EXT, d->depth_target->name);
    glEnable(GL_SCISSOR_TEST);
    glScissor(physical(d->scissor.x), direct ? gl98_height-physical(d->scissor.y+d->scissor.height) : physical(d->scissor.y),
              physical(d->scissor.x+d->scissor.width)-physical(d->scissor.x),
              physical(d->scissor.y+d->scissor.height)-physical(d->scissor.y));
    if (d->clear_color) {
        const float *c = d->clear_color_rgba;
        color->cleared = !d->scissor.x && !d->scissor.y && d->scissor.width == color->w &&
                         d->scissor.height == color->h && c[3] == 1;
        memcpy(color->clear_rgb, c, sizeof color->clear_rgb);
        glClearColor(c[0], c[1], c[2], c[3]);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    if (d->clear_depth) {
        glDepthMask(GL_TRUE);
        glClearDepthf(d->clear_depth_value);
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    // Departure and return skip FlightStarfield_Render. Consume any
    // pending tunnel here before the first depth-tested world batch.
    if(color->modern_height && d->depth_target && fx_enabled(FX_HYPER)) fx_sky();
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    return &d->command_buffer->pass;
}
void Aeron_EndRenderPass(AeronRenderPass *p) { glDisable(GL_SCISSOR_TEST); }

// Only Aeron's projected-triangle pair has a fixed-function equivalent here.
AeronShader *Aeron_CreateShader(const AeronShaderDesc *d)
{
    if (strcmp(d->name, "aeron_dx5_projected_triangle.vert") &&
        strcmp(d->name, "aeron_dx5_projected_triangle.frag")) return NULL;
    AeronShader *s = malloc(sizeof *s);
    if (s) s->stage = d->stage;
    return s;
}
void Aeron_DestroyShader(AeronShader *s) { free(s); }

typedef struct {
    float xyzw[4]; // x, y, window depth and reciprocal w
    uint8_t rgba[4], specular[4];
    float uv[2];
} Vertex;

AeronGraphicsPipeline *Aeron_CreateGraphicsPipeline(const AeronGraphicsPipelineDesc *d)
{
    if (d->vertex_shader->stage != AERON_SHADER_STAGE_VERTEX ||
        d->fragment_shader->stage != AERON_SHADER_STAGE_FRAGMENT ||
        d->vertex_buffer_count != 1 || d->vertex_buffers[0].stride != sizeof(Vertex) ||
        d->attribute_count != 3 || d->attributes[0].offset ||
        d->attributes[1].offset != offsetof(Vertex, rgba) || d->attributes[2].offset != offsetof(Vertex, uv))
        return NULL;
    AeronGraphicsPipeline *p = malloc(sizeof *p);
    if (p) *p = (AeronGraphicsPipeline){d->depth, d->blend.enabled};
    return p;
}
void Aeron_DestroyGraphicsPipeline(AeronGraphicsPipeline *p) { free(p); }

void Aeron_BindGraphicsPipeline(AeronRenderPass *pass, AeronGraphicsPipeline *p)
{
    static const GLenum compare[] = {GL_ALWAYS, GL_LESS, GL_LEQUAL, GL_EQUAL, GL_GREATER, GL_GEQUAL};
    if (p->depth.depth_test) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    glDepthFunc(compare[p->depth.compare]);
    glDepthMask(p->depth.depth_write ? GL_TRUE : GL_FALSE);
    if (p->blend) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else glDisable(GL_BLEND);
}

AeronSampler *Aeron_CreateSampler(const AeronSamplerDesc *d)
{
    AeronSampler *s = malloc(sizeof *s);
    if (s) s->desc = *d;
    return s;
}
void Aeron_DestroySampler(AeronSampler *s) { free(s); }
void Aeron_BindTextureSampler(AeronRenderPass *pass, AeronShaderStage stage, uint32_t slot,
                              AeronTexture *t, AeronSampler *s)
{
    const AeronSamplerDesc *d = &s->desc;
    glBindTexture(GL_TEXTURE_2D, t->name);
    GLenum min = d->min_filter == AERON_FILTER_LINEAR ? GL_LINEAR : GL_NEAREST;
    // Pinedra builds missing mip levels for DX5 materials when requested by
    // the minification filter. Keep small textures and render targets intact.
    int force = gl98_modern && gl98_mipmaps != GL98_MIP_PINEDRA &&
                !t->fbo && t->w >= 32 && t->h >= 32;
    if (force || (t->levels > 1 && d->max_lod > 0)) {
        int linear = force ? gl98_mipmaps == GL98_MIP_SMOOTH : d->mip_filter == AERON_FILTER_LINEAR;
        min = min == GL_LINEAR ? (linear ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_NEAREST)
                               : (linear ? GL_NEAREST_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST);
    }
    params(min, d->mag_filter == AERON_FILTER_LINEAR ? GL_LINEAR : GL_NEAREST,
           d->address_u == AERON_ADDRESS_REPEAT ? GL_REPEAT : GL_CLAMP_TO_EDGE);
}

void Aeron_BindUniformData(AeronRenderPass *p, AeronShaderStage stage, uint32_t slot, const void *data, uint32_t size)
{
    const float *v = data;
    if (stage == AERON_SHADER_STAGE_VERTEX) {
        // GL_WINDOW_VERTICES_PND consumes the projected coordinates directly.
        if (size != 32 || v[4] != 1 || v[5] != 0) Aeron_RequestFatalRendererError("Unexpected DX5 depth mapping");
        return;
    }
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, v[0] == 1 ? GL_REPLACE : GL_MODULATE);
    if (v[1]) {
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER, 0);
    } else glDisable(GL_ALPHA_TEST);
}

void Aeron_BindVertexBuffer(AeronRenderPass *p, uint32_t slot, AeronBuffer *b, uint32_t offset)
{
    p->vertices = b->bytes + offset;
    if (!p->color->modern_height || gl98_scale==1.f) return;
    if (b->used > scaled_bytes) {
        void *larger = realloc(scaled_vertices, b->used);
        if (!larger) { Aeron_RequestFatalRendererError("Projected vertex buffer"); return; }
        scaled_vertices = larger;
        scaled_bytes = b->used;
    }
    // Projected floats still carry subpixel positions and reciprocal W.
    // Transform once per scene segment before Pinedra rasterizes triangles.
    const Vertex *src = (const Vertex *)b->bytes;
    Vertex *dst = scaled_vertices;
    for (size_t i = 0; i < b->used / sizeof(Vertex); ++i) {
        dst[i] = src[i];
        dst[i].xyzw[0] *= gl98_scale;
        dst[i].xyzw[1] *= gl98_scale;
    }
    p->vertices = (const uint8_t *)dst + offset;
}
void Aeron_BindIndexBuffer(AeronRenderPass *p, AeronBuffer *b, AeronIndexFormat fmt, uint32_t offset)
{
    p->indices = (const uint16_t *)(b->bytes + offset);
}
void Aeron_DrawIndexed(AeronRenderPass *p, uint32_t count, uint32_t first, int32_t base)
{
    p->color->cleared = 0;
    const Vertex *v = (const Vertex *)p->vertices + base;
    if(p->color->modern_height && (fx_enabled(FX_LIGHTS) || fx_enabled(FX_SPECULAR))) {
        // Vertices shared by adjacent triangles need separate face normals.
        // Leave the DX5 stream untouched for repeat submissions.
        static Vertex lit[384];
        for(unsigned start=0; start<count; ) {
            unsigned n=count-start;
            if(n>384) n=384;
            for(unsigned i=0;i<n;i++) lit[i]=v[p->indices[first+start+i]];
            for(unsigned i=0;i+2<n;i+=3) {
                Vertex *a=lit+i;
                fx_shade(a[0].xyzw,a[1].xyzw,a[2].xyzw,a[0].rgba,a[1].rgba,a[2].rgba,0);
            }
            glVertexPointer(4,GL_FLOAT,sizeof *lit,lit->xyzw);
            glColorPointer(4,GL_UNSIGNED_BYTE,sizeof *lit,lit->rgba);
            material_uv(p,sizeof *lit,lit->uv);
            glDrawArrays(GL_TRIANGLES,0,n);
            start+=n;
        }
        triangles+=count/3;
        return;
    }
    glVertexPointer(4, GL_FLOAT, sizeof *v, v->xyzw);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof *v, v->rgba);
    material_uv(p,sizeof *v,v->uv);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, p->indices + first);
    triangles += count / 3;
}
