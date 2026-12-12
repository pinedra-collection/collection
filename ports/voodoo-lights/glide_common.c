/* glide_common.c - The Glide 2.x calls Voodoo Lights makes, over a backend (vl_backend.h):
 * - the render state (texture on or off, the texture, the blend factors), handed to the backend when a
 *   draw needs it;
 * - Glide's screen-space vertices (x and y with the snap bias, 1/w, colours 0 to 255, s/w and t/w in
 *   texture units of 0 to 256) as the backend's (VLVert);
 * - grDrawPolygon as a triangle fan, grAADrawLine as a thin quad;
 * - the .3df textures, read and converted to RGBA8888 with every mip level down to 1 x 1;
 * - counts of what was drawn and of anything odd (vl_stats), printed when the program ends. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "glide.h"
#include "vl_backend.h"

VLStats vl_stats;

/* Lines (grAADrawLine) become quads this wide, in virtual 800x600 pixels.
 * Glide drew a 1-pixel line plus an antialiased fringe. */
#define VL_LINE_WIDTH 1.5f

static int opened = 0;

static VLState st      = { 0, -1, GR_BLEND_ONE, GR_BLEND_ZERO };
static VLState applied = { -1, -2, -1, -1 };

/* ------------------------------------------------------------------ */
/* textures                                                            */

#define VL_MAX_TEX 32

typedef struct {
    int used;
    int format;
    int w, h;            /* largest level */
    int nlevels;         /* as allocated (large_lod..small_lod) */
    int mipmap;          /* GR_MIPMAP_* != DISABLE */
    float s_range;       /* texture units spanned by the width (256 for the larger side) */
    float t_range;
} VLTex;

static VLTex texs[VL_MAX_TEX];

int vl_texel_bytes(int format)
{
    switch (format) {
    case GR_TEXFMT_RGB_332: case GR_TEXFMT_YIQ_422: case GR_TEXFMT_ALPHA_8:
    case GR_TEXFMT_INTENSITY_8: case GR_TEXFMT_ALPHA_INTENSITY_44: case GR_TEXFMT_P_8:
        return 1;
    case GR_TEXFMT_ARGB_8332: case GR_TEXFMT_AYIQ_8422: case GR_TEXFMT_RGB_565:
    case GR_TEXFMT_ARGB_1555: case GR_TEXFMT_ARGB_4444: case GR_TEXFMT_ALPHA_INTENSITY_88:
    case GR_TEXFMT_AP_88:
        return 2;
    case GR_TEXFMT_ARGB_8888:
        return 4;
    default:
        return 0;
    }
}

static uint8_t x5(unsigned v) { return (uint8_t)((v << 3) | (v >> 2)); }
static uint8_t x6(unsigned v) { return (uint8_t)((v << 2) | (v >> 4)); }
static uint8_t x4(unsigned v) { return (uint8_t)(v * 17); }
static uint8_t x3(unsigned v) { return (uint8_t)((v * 255 + 3) / 7); }
static uint8_t x2(unsigned v) { return (uint8_t)(v * 85); }

int vl_texels_to_rgba(int format, const void *src, int n, uint8_t *d)
{
    const uint8_t  *b = (const uint8_t *)src;
    const uint16_t *w = (const uint16_t *)src;
    const uint32_t *l = (const uint32_t *)src;
    int i;

    for (i = 0; i < n; i++, d += 4) {
        unsigned v;
        switch (format) {
        case GR_TEXFMT_RGB_332:
            v = b[i]; d[0] = x3((v >> 5) & 7); d[1] = x3((v >> 2) & 7); d[2] = x2(v & 3); d[3] = 255;
            break;
        case GR_TEXFMT_ALPHA_8:                       /* alpha replicated into colour */
            v = b[i]; d[0] = d[1] = d[2] = d[3] = (uint8_t)v;
            break;
        case GR_TEXFMT_INTENSITY_8:
            v = b[i]; d[0] = d[1] = d[2] = (uint8_t)v; d[3] = 255;
            break;
        case GR_TEXFMT_ALPHA_INTENSITY_44:
            v = b[i]; d[0] = d[1] = d[2] = x4(v & 15); d[3] = x4(v >> 4);
            break;
        case GR_TEXFMT_ARGB_8332:
            v = w[i]; d[0] = x3((v >> 5) & 7); d[1] = x3((v >> 2) & 7); d[2] = x2(v & 3);
            d[3] = (uint8_t)(v >> 8);
            break;
        case GR_TEXFMT_RGB_565:
            v = w[i]; d[0] = x5((v >> 11) & 31); d[1] = x6((v >> 5) & 63); d[2] = x5(v & 31); d[3] = 255;
            break;
        case GR_TEXFMT_ARGB_1555:
            v = w[i]; d[0] = x5((v >> 10) & 31); d[1] = x5((v >> 5) & 31); d[2] = x5(v & 31);
            d[3] = (v & 0x8000) ? 255 : 0;
            break;
        case GR_TEXFMT_ARGB_4444:
            v = w[i]; d[0] = x4((v >> 8) & 15); d[1] = x4((v >> 4) & 15); d[2] = x4(v & 15);
            d[3] = x4(v >> 12);
            break;
        case GR_TEXFMT_ALPHA_INTENSITY_88:
            v = w[i]; d[0] = d[1] = d[2] = (uint8_t)(v & 255); d[3] = (uint8_t)(v >> 8);
            break;
        case GR_TEXFMT_ARGB_8888:
            v = l[i]; d[0] = (uint8_t)(v >> 16); d[1] = (uint8_t)(v >> 8); d[2] = (uint8_t)v;
            d[3] = (uint8_t)(v >> 24);
            break;
        default:                                      /* YIQ, P8, AP88: need tables */
            return 0;
        }
    }
    return 1;
}

static int lod_size(int lod) { return 256 >> lod; }

/* width and height of the largest level from LOD and aspect ratio */
static void aspect_dims(int large, int aspect, int *w, int *h)
{
    static const int shift[7] = { 3, 2, 1, 0, 1, 2, 3 };
    int s = (aspect >= 0 && aspect <= 6) ? shift[aspect] : 0;
    *w = *h = large;
    if (aspect < GR_ASPECT_1x1) *h = large >> s;
    else if (aspect > GR_ASPECT_1x1) *w = large >> s;
    if (*w < 1) *w = 1;
    if (*h < 1) *h = 1;
}

GrMipMapId_t guTexAllocateMemory(GrChipID_t tmu, FxU8 odd_even_mask,
                                 int width, int height, GrTextureFormat_t format,
                                 int mm_mode, GrLOD_t small_lod, GrLOD_t large_lod,
                                 GrAspectRatio_t aspect, int s_clamp, int t_clamp,
                                 int minfilter, int magfilter, float lod_bias,
                                 FxBool trilinear)
{
    int id, w, h;
    (void)tmu; (void)odd_even_mask; (void)s_clamp; (void)t_clamp;
    (void)minfilter; (void)magfilter; (void)lod_bias; (void)trilinear;
    /* The only caller (tex.c) asks for wrap, bilinear, GR_MIPMAP_NEAREST,
     * no LOD bias, no trilinear; the backends hard-wire exactly that. */

    if (small_lod < large_lod || large_lod < GR_LOD_256 || small_lod > GR_LOD_1)
        return GR_NULL_MIPMAP_HANDLE;
    aspect_dims(lod_size(large_lod), aspect, &w, &h);
    if (w != width || h != height) {
        fprintf(stderr, "guTexAllocateMemory: %dx%d does not match LOD/aspect (%dx%d)\n",
                width, height, w, h);
        return GR_NULL_MIPMAP_HANDLE;
    }
    if (!vl_texel_bytes(format)) return GR_NULL_MIPMAP_HANDLE;

    for (id = 0; id < VL_MAX_TEX; id++)
        if (!texs[id].used) break;
    if (id == VL_MAX_TEX) return GR_NULL_MIPMAP_HANDLE;

    texs[id].used = 1;
    texs[id].format = format;
    texs[id].w = w;
    texs[id].h = h;
    texs[id].nlevels = small_lod - large_lod + 1;
    texs[id].mipmap = (mm_mode != GR_MIPMAP_DISABLE);
    /* Glide texture space: the larger side spans 0..256 */
    texs[id].s_range = 256.0f * (float)w / (float)(w > h ? w : h);
    texs[id].t_range = 256.0f * (float)h / (float)(w > h ? w : h);
    return (GrMipMapId_t)id;
}

FxBool guTexDownloadMipMap(GrMipMapId_t mmid, const void *src, const GuNccTable *ncc)
{
    VLTex *t;
    uint8_t *levels[16];
    const uint8_t *p = (const uint8_t *)src;
    int i, n, bpp, full, nomip;
    const char *env = getenv("VL_NOMIPMAP");
    (void)ncc;

    if (mmid >= VL_MAX_TEX || !texs[mmid].used) return FXFALSE;
    t = &texs[mmid];
    bpp = vl_texel_bytes(t->format);
    nomip = (env && *env && *env != '0') || !t->mipmap;

    /* levels in the file */
    n = nomip ? 1 : t->nlevels;
    for (i = 0; i < n; i++) {
        int lw = t->w >> i, lh = t->h >> i;
        if (lw < 1) lw = 1;
        if (lh < 1) lh = 1;
        levels[i] = (uint8_t *)malloc((size_t)lw * lh * 4);
        if (!levels[i] || !vl_texels_to_rgba(t->format, p, lw * lh, levels[i])) {
            fprintf(stderr, "guTexDownloadMipMap: cannot convert format %d\n", t->format);
            while (i >= 0) free(levels[i--]);
            return FXFALSE;
        }
        p += (size_t)lw * lh * bpp;
    }
    /* OpenGL needs the chain down to 1x1 for mipmapping: box-filter any
     * levels the file stops short of. */
    full = n;
    if (!nomip) {
        int lw = t->w >> (n - 1), lh = t->h >> (n - 1);
        if (lw < 1) lw = 1;
        if (lh < 1) lh = 1;
        while ((lw > 1 || lh > 1) && full < 16) {
            int nw = lw > 1 ? lw / 2 : 1, nh = lh > 1 ? lh / 2 : 1, x, y, c;
            uint8_t *prev = levels[full - 1], *dst = (uint8_t *)malloc((size_t)nw * nh * 4);
            if (!dst) break;
            for (y = 0; y < nh; y++)
                for (x = 0; x < nw; x++)
                    for (c = 0; c < 4; c++) {
                        int x0 = x * lw / nw, y0 = y * lh / nh;
                        int x1 = lw > 1 ? x0 + 1 : x0, y1 = lh > 1 ? y0 + 1 : y0;
                        dst[(y * nw + x) * 4 + c] = (uint8_t)((
                            prev[(y0 * lw + x0) * 4 + c] + prev[(y0 * lw + x1) * 4 + c] +
                            prev[(y1 * lw + x0) * 4 + c] + prev[(y1 * lw + x1) * 4 + c] + 2) / 4);
                    }
            levels[full++] = dst;
            lw = nw; lh = nh;
        }
    }
    be_tex_upload((int)mmid, t->w, t->h, full, levels);
    for (i = 0; i < full; i++) free(levels[i]);
    return FXTRUE;
}

void guTexSource(GrMipMapId_t mmid)
{
    st.tex = (mmid < VL_MAX_TEX && texs[mmid].used) ? (int)mmid : -1;
}

/* ------------------------------------------------------------------ */
/* .3df files: a text header, then every LOD (largest first), 16- and
 * 32-bit texels stored big-endian.                                     */

static const struct { const char *name; int fmt; } fmt_names[] = {
    { "rgb332", GR_TEXFMT_RGB_332 },       { "yiq", GR_TEXFMT_YIQ_422 },
    { "a8", GR_TEXFMT_ALPHA_8 },           { "i8", GR_TEXFMT_INTENSITY_8 },
    { "ai44", GR_TEXFMT_ALPHA_INTENSITY_44 }, { "p8", GR_TEXFMT_P_8 },
    { "argb8332", GR_TEXFMT_ARGB_8332 },   { "ayiq8422", GR_TEXFMT_AYIQ_8422 },
    { "rgb565", GR_TEXFMT_RGB_565 },       { "argb1555", GR_TEXFMT_ARGB_1555 },
    { "argb4444", GR_TEXFMT_ARGB_4444 },   { "ai88", GR_TEXFMT_ALPHA_INTENSITY_88 },
    { "ap88", GR_TEXFMT_AP_88 },           { "argb8888", GR_TEXFMT_ARGB_8888 },
};

static int size_to_lod(int n)
{
    int lod;
    for (lod = GR_LOD_256; lod <= GR_LOD_1; lod++)
        if (lod_size(lod) == n) return lod;
    return -1;
}

static int aspect_from(int aw, int ah)
{
    if (aw == ah) return GR_ASPECT_1x1;
    if (ah == 1) return aw == 2 ? GR_ASPECT_2x1 : aw == 4 ? GR_ASPECT_4x1 : aw == 8 ? GR_ASPECT_8x1 : -1;
    if (aw == 1) return ah == 2 ? GR_ASPECT_1x2 : ah == 4 ? GR_ASPECT_1x4 : ah == 8 ? GR_ASPECT_1x8 : -1;
    return -1;
}

/* Parses the header; leaves fp at the first texel. */
static FxBool read_3df_header(FILE *fp, Gu3dfInfo *info, const char *filename)
{
    char line[128], fmtname[32];
    int small_n, large_n, aw, ah, w, h, i, lod;
    size_t total = 0;

    if (!fgets(line, sizeof line, fp) || strncmp(line, "3df v", 5) != 0) goto bad;
    if (!fgets(line, sizeof line, fp) || sscanf(line, "%31s", fmtname) != 1) goto bad;
    if (!fgets(line, sizeof line, fp) || sscanf(line, "lod range: %d %d", &small_n, &large_n) != 2) goto bad;
    if (!fgets(line, sizeof line, fp) || sscanf(line, "aspect ratio: %d %d", &aw, &ah) != 2) goto bad;

    info->header.format = -1;
    for (i = 0; i < (int)(sizeof fmt_names / sizeof fmt_names[0]); i++)
        if (strcmp(fmtname, fmt_names[i].name) == 0) info->header.format = fmt_names[i].fmt;
    info->header.small_lod = size_to_lod(small_n);
    info->header.large_lod = size_to_lod(large_n);
    info->header.aspect_ratio = aspect_from(aw, ah);
    if (info->header.format < 0 || info->header.small_lod < 0 || info->header.large_lod < 0 ||
        info->header.aspect_ratio < 0 || info->header.small_lod < info->header.large_lod) {
        fprintf(stderr, "%s: unsupported 3df header (%s, lod %d..%d, aspect %d:%d)\n",
                filename, fmtname, small_n, large_n, aw, ah);
        return FXFALSE;
    }
    if (!vl_texel_bytes(info->header.format) ||
        info->header.format == GR_TEXFMT_YIQ_422 || info->header.format == GR_TEXFMT_AYIQ_8422 ||
        info->header.format == GR_TEXFMT_P_8 || info->header.format == GR_TEXFMT_AP_88) {
        fprintf(stderr, "%s: format %s needs a palette/NCC table; not supported\n", filename, fmtname);
        return FXFALSE;
    }
    aspect_dims(large_n, info->header.aspect_ratio, &w, &h);
    info->header.width = (FxU32)w;
    info->header.height = (FxU32)h;
    for (lod = info->header.large_lod; lod <= info->header.small_lod; lod++) {
        int k = lod - info->header.large_lod, lw = w >> k, lh = h >> k;
        if (lw < 1) lw = 1;
        if (lh < 1) lh = 1;
        total += (size_t)lw * lh * vl_texel_bytes(info->header.format);
    }
    info->mem_required = (FxU32)total;
    return FXTRUE;
bad:
    fprintf(stderr, "%s: not a 3df v1.x file\n", filename);
    return FXFALSE;
}

FxBool gu3dfGetInfo(const char *filename, Gu3dfInfo *info)
{
    FILE *fp = fopen(filename, "rb");
    FxBool ok;
    if (!fp) {
        fprintf(stderr, "%s: cannot open\n", filename);
        return FXFALSE;
    }
    ok = read_3df_header(fp, info, filename);
    fclose(fp);
    return ok;
}

FxBool gu3dfLoad(const char *filename, Gu3dfInfo *info)
{
    FILE *fp = fopen(filename, "rb");
    size_t i, n;
    int bpp;
    uint8_t *d = (uint8_t *)info->data;

    if (!fp) return FXFALSE;
    if (!read_3df_header(fp, info, filename) || !d) { fclose(fp); return FXFALSE; }
    if (fread(d, 1, info->mem_required, fp) != info->mem_required) {
        fprintf(stderr, "%s: file is shorter than its header says\n", filename);
        fclose(fp);
        return FXFALSE;
    }
    fclose(fp);

    /* big-endian file -> host order */
    bpp = vl_texel_bytes(info->header.format);
    n = info->mem_required / (size_t)bpp;
    if (bpp == 2) {
        uint16_t *w = (uint16_t *)info->data;
        for (i = 0; i < n; i++) w[i] = (uint16_t)((d[2 * i] << 8) | d[2 * i + 1]);
    } else if (bpp == 4) {
        uint32_t *l = (uint32_t *)info->data;
        for (i = 0; i < n; i++)
            l[i] = ((uint32_t)d[4 * i] << 24) | ((uint32_t)d[4 * i + 1] << 16) |
                   ((uint32_t)d[4 * i + 2] << 8) | d[4 * i + 3];
    }
    return FXTRUE;
}

/* ------------------------------------------------------------------ */
/* setup and buffers                                                   */

void grGlideInit(void) { memset(&vl_stats, 0, sizeof vl_stats); }
void grGlideShutdown(void) {}

FxBool grSstQueryHardware(GrHwConfiguration *hw)
{
    memset(hw, 0, sizeof *hw);
    hw->num_sst = 1;
    hw->SSTs[0].type = GR_SSTTYPE_VOODOO;
    return FXTRUE;
}

void grSstSelect(int which) { (void)which; }

FxBool grSstWinOpen(FxU32 hwnd, int resolution, int refresh, int color_format,
                    int origin, int n_color_buffers, int n_aux_buffers)
{
    /* Voodoo Lights asks for 800x600 @ 75 Hz, ABGR, lower-left origin, double
     * buffered, no aux buffer. The backend opens the display at its own mode
     * and maps the 800x600 virtual screen onto it, y up. */
    (void)hwnd; (void)resolution; (void)refresh; (void)color_format;
    (void)origin; (void)n_color_buffers; (void)n_aux_buffers;
    if (opened) return FXTRUE;
    if (!be_open()) return FXFALSE;
    opened = 1;
    applied.textured = -1;
    return FXTRUE;
}

void grSstWinClose(void)
{
    int i;
    if (!opened) return;
    for (i = 0; i < VL_MAX_TEX; i++)
        if (texs[i].used) { be_tex_free(i); texs[i].used = 0; }
    be_close();
    opened = 0;
}

void grSstControl(FxU32 code) { (void)code; }
void grDepthBufferMode(int mode) { (void)mode; }   /* never anything but disabled */
void grRenderBuffer(int buffer) { (void)buffer; }  /* always the back buffer */
void grCullMode(int mode) { (void)mode; }          /* culling stays off */
void grHints(int type, FxU32 mask) { (void)type; (void)mask; }

/* The 3Dfx logo in the corner: not drawn. */
void grGlideShamelessPlug(FxBool on) { (void)on; }

void grBufferClear(GrColor_t color, GrAlpha_t alpha, FxU16 depth)
{
    /* GR_COLORFORMAT_ABGR: red in the low byte */
    (void)alpha; (void)depth;
    if (!opened) return;
    be_clear((uint8_t)(color & 255), (uint8_t)((color >> 8) & 255), (uint8_t)((color >> 16) & 255));
}

void grBufferSwap(int swap_interval)
{
    /* Pacing is done by the main loop (25 Hz), not by the swap interval. */
    (void)swap_interval;
    if (!opened) return;
    vl_stats.frames++;
    if (vl_stats.tris_this_frame > vl_stats.tris_max_frame)
        vl_stats.tris_max_frame = vl_stats.tris_this_frame;
    vl_stats.tris_this_frame = 0;
    be_swap();
}

int grBufferNumPending(void) { return 0; }

void grColorMask(FxBool rgb, FxBool alpha)
{
    if (opened) be_color_mask(rgb, alpha);
}

/* ------------------------------------------------------------------ */
/* combine and blend                                                   */

void grTexCombineFunction(GrChipID_t tmu, int func)
{
    /* Only GR_TEXTURECOMBINE_DECAL (texture as is) is ever used. */
    (void)tmu; (void)func;
}

void guColorCombineFunction(int func)
{
    switch (func) {
    case GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB: st.textured = 1; break;   /* GL_MODULATE */
    case GR_COLORCOMBINE_ITRGB:               st.textured = 0; break;   /* vertex colour */
    default: {
        static int warned = 0;
        if (!warned++) fprintf(stderr, "guColorCombineFunction(%d) not mapped; using texture*colour\n", func);
        st.textured = 1;
    }
    }
}

/* Every use selects the iterated (vertex) alpha. The textures used carry no
 * alpha (rgb565, i8: alpha 255), so GL_MODULATE gives the same result. */
void guAlphaSource(int mode) { (void)mode; }

void grAlphaCombine(int func, int factor, int local, int other, FxBool invert)
{
    /* Only cell_tp6: SCALE_OTHER * ONE with OTHER_ITERATED = vertex alpha. */
    (void)func; (void)factor; (void)local; (void)other; (void)invert;
}

void grAlphaBlendFunction(int rgb_sf, int rgb_df, int alpha_sf, int alpha_df)
{
    /* The alpha factors only affect the alpha buffer, which is never written
     * (grColorMask(FXTRUE, FXFALSE)). */
    (void)alpha_sf; (void)alpha_df;
    st.blend_src = rgb_sf;
    st.blend_dst = rgb_df;
}

static void apply_state(void)
{
    if (st.textured != applied.textured || st.tex != applied.tex ||
        st.blend_src != applied.blend_src || st.blend_dst != applied.blend_dst) {
        be_set_state(&st);
        applied = st;
    }
}

/* ------------------------------------------------------------------ */
/* vertices                                                            */

static int finite3(float a, float b, float c) { return isfinite(a) && isfinite(b) && isfinite(c); }

static uint8_t clamp255(float v)
{
    if (!(v >= 0.0f)) { vl_stats.colour_clamped++; return 0; }   /* also catches NaN */
    if (v > 255.0f) {
        if (v > 255.5f) vl_stats.colour_clamped++;
        return 255;
    }
    return (uint8_t)(v + 0.5f);
}

/* Returns 0 if the vertex can't be used (non-finite position). */
static int convert(const GrVertex *v, VLVert *o)
{
    if (!finite3(v->x, v->y, v->oow) || !finite3(v->r, v->g, v->b) || !isfinite(v->a)) {
        vl_stats.nonfinite++;
        return 0;
    }
    o->x = v->x - VL_VERTEX_BIAS;
    o->y = v->y - VL_VERTEX_BIAS;
    o->r = clamp255(v->r);
    o->g = clamp255(v->g);
    o->b = clamp255(v->b);
    o->a = clamp255(v->a);
    o->s = o->t = 0.0f;
    if (st.textured) {
        if (st.tex < 0) {
            vl_stats.tex_bind_without_texture++;
        } else if (v->oow != 0.0f && isfinite(v->tmuvtx[0].sow) && isfinite(v->tmuvtx[0].tow)) {
            /* Glide passes s*(1/w) and t*(1/w); dividing by 1/w gives s and t
             * in texture units (0..256). The sprites are flat in camera
             * space, so 1/w is the same at all four corners and affine
             * interpolation of s and t is exact. */
            float s = v->tmuvtx[0].sow / v->oow, t = v->tmuvtx[0].tow / v->oow;
            if (s < -1.0f || s > 257.0f || t < -1.0f || t > 257.0f) vl_stats.st_out_of_range++;
            o->s = s / texs[st.tex].s_range;
            o->t = t / texs[st.tex].t_range;
        } else {
            vl_stats.nonfinite++;
        }
    }
    return 1;
}

static void emit(const VLVert *a, const VLVert *b, const VLVert *c)
{
    be_triangle(a, b, c);
    vl_stats.triangles++;
    vl_stats.tris_this_frame++;
}

void grDrawPolygon(int nverts, const int ilist[], const GrVertex vlist[])
{
    VLVert v[64];
    int i;

    if (!opened || nverts < 3) return;
    if (nverts > 64) nverts = 64;
    for (i = 0; i < nverts; i++) {
        if (!convert(&vlist[ilist[i]], &v[i])) return;
        if (v[i].x < -2.0f || v[i].x > VL_VIRTUAL_W + 2.0f ||
            v[i].y < -2.0f || v[i].y > VL_VIRTUAL_H + 2.0f)
            vl_stats.xy_out_of_range++;
    }
    apply_state();
    vl_stats.polygons++;
    for (i = 1; i + 1 < nverts; i++) emit(&v[0], &v[i], &v[i + 1]);   /* convex: fan */
}

void grAADrawLine(const GrVertex *a, const GrVertex *b)
{
    VLVert p, q, q0, q1, q2, q3;
    float dx, dy, len, nx, ny;

    if (!opened) return;
    if (!(a->oow > 0.0f) || !(b->oow > 0.0f)) {        /* an end behind the camera */
        vl_stats.lines_skipped_behind++;
        return;
    }
    if (!convert(a, &p) || !convert(b, &q)) return;
    if (p.x < 0 || p.x > VL_VIRTUAL_W || p.y < 0 || p.y > VL_VIRTUAL_H ||
        q.x < 0 || q.x > VL_VIRTUAL_W || q.y < 0 || q.y > VL_VIRTUAL_H)
        vl_stats.line_xy_offscreen++;
    dx = q.x - p.x;
    dy = q.y - p.y;
    len = sqrtf(dx * dx + dy * dy);
    if (len < 0.01f) {
        vl_stats.lines_skipped_short++;
        return;
    }
    nx = -dy / len * (VL_LINE_WIDTH * 0.5f);
    ny = dx / len * (VL_LINE_WIDTH * 0.5f);
    q0 = p; q0.x += nx; q0.y += ny;
    q1 = p; q1.x -= nx; q1.y -= ny;
    q2 = q; q2.x -= nx; q2.y -= ny;
    q3 = q; q3.x += nx; q3.y += ny;
    apply_state();
    vl_stats.lines++;
    emit(&q0, &q1, &q2);
    emit(&q0, &q2, &q3);
}

void vl_stats_print(FILE *out)
{
    const VLStats *s = &vl_stats;
    long f = s->frames ? s->frames : 1;
    fprintf(out, "frames %ld | triangles %ld (avg %.1f, max %ld per frame) | polygons %ld | lines %ld\n",
            s->frames, s->triangles, (double)s->triangles / f, s->tris_max_frame, s->polygons, s->lines);
    fprintf(out, "lines skipped: behind camera %ld, zero length %ld | line ends off screen %ld\n",
            s->lines_skipped_behind, s->lines_skipped_short, s->line_xy_offscreen);
    fprintf(out, "anomalies: non-finite %ld | polygon xy outside screen %ld | colour clamped %ld | "
                 "s/t outside 0..256 %ld | textured draw without texture %ld\n",
            s->nonfinite, s->xy_out_of_range, s->colour_clamped, s->st_out_of_range,
            s->tex_bind_without_texture);
}
