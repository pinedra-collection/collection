/* test_vr2_textures.c - 06-powervr2.patch: every texel of a texture has the place the chip looks for it, up to 1024 x 1024,
 * and a full texture memory never waits for the fence of the frame that is still being recorded: it would not come. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct pnd_dev pnd_dev;
static pnd_dev *D_;
static uint32_t frames, fence, sent;     /* sent: the last frame whose fence will come */
static struct { int open; uint32_t stream_k; } R;
static int g12_ntex = 1;
static uint32_t dev_fence_read(pnd_dev *d) { (void)d; return fence; }
static void dev_fence_wait(pnd_dev *d, uint32_t v)
{
    (void)d;
    if ((int32_t)(v - sent) > 0) { printf("FAIL: waits for frame %u, sent are those up to %u\n", v, sent); exit(1); }
    if ((int32_t)(v - fence) > 0) fence = v;
}
#include VR2_FN

static int fails;
static void check(int ok, const char *what) { if (!ok) { printf("FAIL: %s\n", what); fails++; } }

/* the chip's order: x and y bit by bit, y first, squares of the shorter side one after the other */
static size_t place(unsigned x, unsigned y, unsigned m)
{
    size_t at = 0;
    unsigned b;
    for (b = 0; 1u << b < m; b++) at |= (size_t)(y >> b & 1) << (2 * b) | (size_t)(x >> b & 1) << (2 * b + 1);
    return at + (size_t)(x / m + y / m) * m * m;
}
static void order(int w, int h)
{
    uint8_t *px = malloc((size_t)w * (size_t)h * 4);
    uint16_t *out = calloc((size_t)w * (size_t)h, 2);
    int x, y, wrong = 0;
    char what[64];
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) {   /* 16 bits that differ from place to place, as ARGB4444 */
        const uint32_t v = (uint32_t)(x * 7 + y * 13 + (x >> 5) * 31 + (y >> 5) * 101) & 0xFFFF;
        uint8_t *p = px + ((size_t)y * (size_t)w + (size_t)x) * 4;
        p[3] = (uint8_t)((v >> 12) * 17); p[0] = (uint8_t)((v >> 8 & 15) * 17); p[1] = (uint8_t)((v >> 4 & 15) * 17); p[2] = (uint8_t)((v & 15) * 17);
    }
    twiddle(out, px, w, h, 2, 0);
    for (y = 0; y < h; y++) for (x = 0; x < w; x++)
        wrong += out[place((unsigned)x, (unsigned)y, (unsigned)(w < h ? w : h))] != ((uint32_t)(x * 7 + y * 13 + (x >> 5) * 31 + (y >> 5) * 101) & 0xFFFF);
    snprintf(what, sizeof what, "%d x %d: %d texels in the wrong place", w, h, wrong);
    check(!wrong, what);
    free(px); free(out);
}

static void memory_all_free(void)
{
    const vblock all = {VRAM_FIRST, VRAM_SIZE - VRAM_FIRST, 0, 0};
    g_nvb = 0; g_vram_live = 0; g_novram = 0;
    vb_insert(0, all);
}
/* a picture of the whole memory, drawn in frame `used`, is replaced while a frame is recorded */
static uint32_t replaced(uint32_t used, int streaming)
{
    vtex v = {0};
    memory_all_free();
    R.open = 1;
    sent = fence = 9;
    R.stream_k = streaming ? 10 : 0;     /* (the core reads frame 10 along: it counts in `frames` already) */
    frames = streaming ? 10 : 9;
    v.off = vram_alloc(VRAM_SIZE - VRAM_FIRST);
    v.used = used;
    if (used <= 9) fence = used - 1;     /* (not drawn yet) */
    vtex_drop(&v);
    return vram_alloc(4096);
}

int main(void)
{
    spread_init();
    order(8, 8); order(256, 256); order(512, 512); order(1024, 1024); order(1024, 512); order(512, 1024); order(64, 1024);
    check(replaced(9, 0) != 0, "a block of the last frame is waited for");
    check(replaced(9, 1) != 0, "a block of the last frame is waited for while the core reads along");
    check(replaced(10, 0) == 0 && g_novram == 1, "a block of the frame being recorded is not waited for");
    check(replaced(10, 1) == 0 && g_novram == 1, "nor while the core reads along");
    if (!fails) printf("textures' order and memory: ok\n");
    return fails != 0;
}
