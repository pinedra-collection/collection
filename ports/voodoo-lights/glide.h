/* glide.h - A stand-in for 3dfx's Glide 2.x header, for Voodoo Lights (ports/voodoo-lights): the types,
 * constants and calls the screensaver uses and nothing more, so that its sources keep their
 * "#include <glide.h>" and their Glide calls. glide_common.c implements the calls (the state, the
 * vertices, the .3df files) over a backend, glide_gl.c (SDL2 and OpenGL 1.x, the ports' runtime).
 *
 * The constants have Glide 2.x's values where they matter (the LODs, the aspect ratios, the texture
 * formats, the blend factors); the others are distinct numbers and no more. */
#ifndef VL_GLIDE_H
#define VL_GLIDE_H

#include <stdint.h>

typedef uint8_t  FxU8;
typedef uint16_t FxU16;
typedef uint32_t FxU32;
typedef int32_t  FxI32;
typedef int      FxBool;
typedef float    FxFloat;

#define FXTRUE  1
#define FXFALSE 0

typedef FxU32 GrColor_t;
typedef FxU8  GrAlpha_t;
typedef FxI32 GrChipID_t;
typedef FxU32 GrMipMapId_t;
typedef FxI32 GrLOD_t;
typedef FxI32 GrAspectRatio_t;
typedef FxI32 GrTextureFormat_t;

#define GR_NULL_MIPMAP_HANDLE ((GrMipMapId_t)-1)

/* The original adds SNAP_BIAS (2^19, defines.h) to every screen x and y, the
 * usual Voodoo trick that snaps a float to 1/16 pixel; the hardware then
 * drops the bias. The shim subtracts it again. */
#define VL_VERTEX_BIAS 524288.0f

/* Virtual screen the original was written for (hw.c: 800x600). */
#define VL_VIRTUAL_W 800
#define VL_VIRTUAL_H 600

/* ---- vertices ---- */
#define GLIDE_NUM_TMU 3
typedef struct {
    float sow, tow, oow;           /* s/w, t/w, 1/w for this TMU */
} GrTmuVertex;

typedef struct {
    float x, y, z;                 /* screen x, y (plus bias) and z */
    float r, g, b;                 /* 0..255 */
    float ooz;
    float a;                       /* 0..255 */
    float oow;                     /* 1/w */
    GrTmuVertex tmuvtx[GLIDE_NUM_TMU];
} GrVertex;

/* ---- hardware query (hw.c) ---- */
#define GR_SSTTYPE_VOODOO 0
#define GR_SSTTYPE_SST96  1
#define GR_SSTTYPE_AT3D   2
#define GR_SSTTYPE_Voodoo2 3
#define GR_MAX_NUM_SST 4
typedef struct {
    int type;
} GrSstConfig_t;
typedef struct {
    int num_sst;
    GrSstConfig_t SSTs[GR_MAX_NUM_SST];
} GrHwConfiguration;

#define GR_RESOLUTION_640x480   7
#define GR_RESOLUTION_800x600   8
#define GR_REFRESH_60Hz         0
#define GR_REFRESH_75Hz         2
#define GR_COLORFORMAT_ARGB     0
#define GR_COLORFORMAT_ABGR     1
#define GR_ORIGIN_UPPER_LEFT    0
#define GR_ORIGIN_LOWER_LEFT    1
#define GR_DEPTHBUFFER_DISABLE  0
#define GR_BUFFER_FRONTBUFFER   0
#define GR_BUFFER_BACKBUFFER    1
#define GR_CULL_DISABLE         0
#define GR_HINT_ALLOW_MIPMAP_DITHER 5
#define GR_CONTROL_ACTIVATE     1
#define GR_CONTROL_DEACTIVATE   2

/* ---- textures ---- */
#define GR_TMU0 0
#define GR_TMU1 1

#define GR_LOD_256 0
#define GR_LOD_128 1
#define GR_LOD_64  2
#define GR_LOD_32  3
#define GR_LOD_16  4
#define GR_LOD_8   5
#define GR_LOD_4   6
#define GR_LOD_2   7
#define GR_LOD_1   8

#define GR_ASPECT_8x1 0
#define GR_ASPECT_4x1 1
#define GR_ASPECT_2x1 2
#define GR_ASPECT_1x1 3
#define GR_ASPECT_1x2 4
#define GR_ASPECT_1x4 5
#define GR_ASPECT_1x8 6

#define GR_TEXFMT_RGB_332             0x0
#define GR_TEXFMT_YIQ_422             0x1
#define GR_TEXFMT_ALPHA_8             0x2
#define GR_TEXFMT_INTENSITY_8         0x3
#define GR_TEXFMT_ALPHA_INTENSITY_44  0x4
#define GR_TEXFMT_P_8                 0x5
#define GR_TEXFMT_ARGB_8332           0x8
#define GR_TEXFMT_AYIQ_8422           0x9
#define GR_TEXFMT_RGB_565             0xa
#define GR_TEXFMT_ARGB_1555           0xb
#define GR_TEXFMT_ARGB_4444           0xc
#define GR_TEXFMT_ALPHA_INTENSITY_88  0xd
#define GR_TEXFMT_AP_88               0xe
#define GR_TEXFMT_ARGB_8888           0x12   /* Glide 3 extension; accepted by the loader */

#define GR_MIPMAPLEVELMASK_EVEN 1
#define GR_MIPMAPLEVELMASK_ODD  2
#define GR_MIPMAPLEVELMASK_BOTH 3

#define GR_MIPMAP_DISABLE       0
#define GR_MIPMAP_NEAREST       1
#define GR_MIPMAP_NEAREST_DITHER 2

#define GR_TEXTURECLAMP_WRAP    0
#define GR_TEXTURECLAMP_CLAMP   1

#define GR_TEXTUREFILTER_POINT_SAMPLED 0
#define GR_TEXTUREFILTER_BILINEAR      1

typedef struct {
    FxU32 width, height;
    int small_lod, large_lod;          /* GR_LOD_* */
    GrAspectRatio_t aspect_ratio;      /* GR_ASPECT_* */
    GrTextureFormat_t format;          /* GR_TEXFMT_* */
} Gu3dfHeader;

typedef struct { FxU8 unused; } GuNccTable;   /* NCC (YIQ) tables: not supported */

typedef struct {
    Gu3dfHeader header;
    void *data;                        /* every LOD, largest first, host byte order */
    FxU32 mem_required;                /* bytes of data */
} Gu3dfInfo;

/* ---- combine / blend ---- */
#define GR_TEXTURECOMBINE_ZERO     0
#define GR_TEXTURECOMBINE_DECAL    1
#define GR_TEXTURECOMBINE_ONE      5

#define GR_COLORCOMBINE_ZERO                 0
#define GR_COLORCOMBINE_CCRGB                1
#define GR_COLORCOMBINE_ITRGB                2
#define GR_COLORCOMBINE_DECAL_TEXTURE        4
#define GR_COLORCOMBINE_TEXTURE_TIMES_CCRGB  5
#define GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB  6

#define GR_ALPHASOURCE_CC_ALPHA              0
#define GR_ALPHASOURCE_ITERATED_ALPHA        1
#define GR_ALPHASOURCE_TEXTURE_ALPHA         2

#define GR_COMBINE_FUNCTION_ZERO             0
#define GR_COMBINE_FUNCTION_LOCAL            1
#define GR_COMBINE_FUNCTION_SCALE_OTHER      3
#define GR_COMBINE_FACTOR_ZERO               0
#define GR_COMBINE_FACTOR_ONE                8
#define GR_COMBINE_LOCAL_ITERATED            0
#define GR_COMBINE_LOCAL_CONSTANT            1
#define GR_COMBINE_OTHER_ITERATED            0
#define GR_COMBINE_OTHER_TEXTURE             1
#define GR_COMBINE_OTHER_CONSTANT            2

/* Glide 2 blend factors (value 2 and 6 mean SRC_ or DST_ COLOR by position) */
#define GR_BLEND_ZERO                  0x0
#define GR_BLEND_SRC_ALPHA             0x1
#define GR_BLEND_SRC_COLOR             0x2
#define GR_BLEND_DST_COLOR             0x2
#define GR_BLEND_DST_ALPHA             0x3
#define GR_BLEND_ONE                   0x4
#define GR_BLEND_ONE_MINUS_SRC_ALPHA   0x5
#define GR_BLEND_ONE_MINUS_SRC_COLOR   0x6
#define GR_BLEND_ONE_MINUS_DST_COLOR   0x6
#define GR_BLEND_ONE_MINUS_DST_ALPHA   0x7
#define GR_BLEND_ALPHA_SATURATE        0xf

/* ---- calls used by Voodoo Lights ---- */
void   grGlideInit(void);
void   grGlideShutdown(void);
FxBool grSstQueryHardware(GrHwConfiguration *hwconfig);
void   grSstSelect(int which_sst);
FxBool grSstWinOpen(FxU32 hwnd, int resolution, int refresh, int color_format,
                    int origin, int n_color_buffers, int n_aux_buffers);
void   grSstWinClose(void);
void   grSstControl(FxU32 code);
void   grDepthBufferMode(int mode);
void   grRenderBuffer(int buffer);
void   grCullMode(int mode);
void   grHints(int hint_type, FxU32 hint_mask);
void   grGlideShamelessPlug(FxBool on);

void   grBufferClear(GrColor_t color, GrAlpha_t alpha, FxU16 depth);
void   grBufferSwap(int swap_interval);
int    grBufferNumPending(void);
void   grColorMask(FxBool rgb, FxBool alpha);

FxBool gu3dfGetInfo(const char *filename, Gu3dfInfo *info);
FxBool gu3dfLoad(const char *filename, Gu3dfInfo *info);
GrMipMapId_t guTexAllocateMemory(GrChipID_t tmu, FxU8 odd_even_mask,
                                 int width, int height, GrTextureFormat_t format,
                                 int mm_mode, GrLOD_t small_lod, GrLOD_t large_lod,
                                 GrAspectRatio_t aspect, int s_clamp, int t_clamp,
                                 int minfilter, int magfilter, float lod_bias,
                                 FxBool trilinear);
FxBool guTexDownloadMipMap(GrMipMapId_t mmid, const void *src, const GuNccTable *ncc);
void   guTexSource(GrMipMapId_t mmid);

void   grTexCombineFunction(GrChipID_t tmu, int func);
void   guColorCombineFunction(int func);
void   guAlphaSource(int mode);
void   grAlphaCombine(int func, int factor, int local, int other, FxBool invert);
void   grAlphaBlendFunction(int rgb_sf, int rgb_df, int alpha_sf, int alpha_df);

void   grDrawPolygon(int nverts, const int ilist[], const GrVertex vlist[]);
void   grAADrawLine(const GrVertex *a, const GrVertex *b);

#endif
