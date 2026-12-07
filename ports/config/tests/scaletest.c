/* scaletest.c - art.c's scaling in linear light (art_scale, art_mip, blit's scale_over): known answers. A flat
 * colour stays flat, a 1-pixel checkerboard halved is the light's average (code 188, not 128), the same size is
 * the picture itself, a thin line keeps its light (on grey: on black the filter's lobes are cut, and it gains some), a mipmap level averages light, a see-through source leaves the
 * picture as it was, a kept copy is read back for its picture's hash alone. Built with stb (tests/run.sh, as artfmt). */
#include "../art.c"

static int bad;

static void check(int ok, const char *what)
{
    if (!ok) {
        printf("FAILED: %s\n", what);
        bad = 1;
    }
}

static uint8_t *image(int w, int h)
{
    uint8_t *p = malloc((size_t)w * h * 4);
    if (!p)
        exit(2);
    return p;
}

static int near(int a, int b, int d) { return a - b <= d && b - a <= d; }

int main(void)
{
    char msg[160];
    art_init();
    /* flat */
    uint8_t *src = image(512, 384), *out = image(700, 500);
    for (int i = 0; i < 512 * 384; i++)
        src[4 * i] = 200, src[4 * i + 1] = 100, src[4 * i + 2] = 50, src[4 * i + 3] = 255;
    int sizes[3][2] = { { 218, 163 }, { 138, 103 }, { 700, 500 } };
    for (int k = 0; k < 3; k++) {
        int w = sizes[k][0], h = sizes[k][1], worst = 0;
        art_scale(src, 512, 384, out, w, h);
        for (int i = 0; i < w * h; i++)
            for (int c = 0; c < 3; c++) {
                int d = abs(out[4 * i + c] - src[c]);
                worst = d > worst ? d : worst;
            }
        snprintf(msg, sizeof msg, "flat colour to %dx%d: off by up to %d", w, h, worst);
        check(worst <= 1 && out[3] == 255, msg);
    }
    /* checkerboard halved: half the light */
    for (int y = 0; y < 384; y++)
        for (int x = 0; x < 512; x++) {
            uint8_t v = (x + y) & 1 ? 255 : 0;
            uint8_t *p = src + 4 * ((size_t)y * 512 + x);
            p[0] = p[1] = p[2] = v, p[3] = 255;
        }
    art_scale(src, 512, 384, out, 256, 192);
    {
        int lo = 255, hi = 0;
        for (int y = 4; y < 188; y++)
            for (int x = 4; x < 252; x++) {
                int v = out[4 * ((size_t)y * 256 + x)];
                lo = v < lo ? v : lo, hi = v > hi ? v : hi;
            }
        snprintf(msg, sizeof msg, "checkerboard halved: %d to %d, 188 wanted (the light's average)", lo, hi);
        check(near(lo, 188, 2) && near(hi, 188, 2), msg);
    }
    /* the same size: itself */
    unsigned r = 1;
    for (int i = 0; i < 512 * 384 * 4; i++) {
        r = r * 1103515245u + 12345u;
        src[i] = (i & 3) == 3 ? 255 : (uint8_t)(r >> 16);
    }
    art_scale(src, 512, 384, out, 512, 384);
    {
        int worst = 0;
        for (int i = 0; i < 512 * 384 * 4; i++)
            worst = abs(out[i] - src[i]) > worst ? abs(out[i] - src[i]) : worst;
        snprintf(msg, sizeof msg, "the same size: off by up to %d", worst);
        check(worst <= 1, msg);
    }
    /* a white line one pixel wide at x 100 on mid grey (where no lobe is cut off at black), halved: its light above
     * the grey, half a pixel's, around x 50 */
    for (int i = 0; i < 512 * 384; i++)
        src[4 * i] = src[4 * i + 1] = src[4 * i + 2] = (i % 512) == 100 ? 255 : 188, src[4 * i + 3] = 255;
    art_scale(src, 512, 384, out, 256, 192);
    {
        float sum = 0, at = 0, grey = lin_of[188];
        for (int x = 0; x < 256; x++) {
            float l = lin_of[out[4 * (96 * 256 + x)]] - grey;
            sum += l, at += l * (x + 0.5f);
        }
        float want = (1 - grey) / 2;
        snprintf(msg, sizeof msg, "a line halved: light %.4f (%.4f wanted) around x %.2f (50.25 wanted)", sum, want,
                 sum > 0 ? at / sum : -1);
        check(fabsf(sum - want) < 0.01f && fabsf(at / sum - 50.25f) < 0.3f, msg);
    }
    /* a mipmap level: the light's average */
    {
        uint8_t lv[16] = { 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 255 };
        art_mip(lv, 2, lv);
        snprintf(msg, sizeof msg, "mip of black and white: %d (188 wanted), alpha %d", lv[0], lv[3]);
        check(near(lv[0], 188, 1) && lv[3] == 255, msg);
    }
    /* a see-through source over the picture: nothing changes */
    {
        uint8_t *pic = image(ART_W, ART_H), *was = image(ART_W, ART_H);
        for (int i = 0; i < ART_W * ART_H * 4; i++)
            pic[i] = was[i] = (uint8_t)(i * 7);
        for (int i = 0; i < 64 * 64; i++)
            src[4 * i] = 255, src[4 * i + 1] = 0, src[4 * i + 2] = 0, src[4 * i + 3] = 0;
        img m = { 64, 64, src };
        blit(pic, &m, (rect){ 0, 0, 64, 64 }, (rect){ 10.5f, 20.25f, 300.7f, 250.1f });
        check(!memcmp(pic, was, (size_t)ART_W * ART_H * 4), "a see-through source changed the picture");
        free(pic), free(was);
    }
    /* kept beside the picture: written, read back the same for its hash, not for another; hash 0 not kept */
    {
        char dir[] = "/tmp/scaletestXXXXXX", path[64];
        uint8_t *again = image(218, 163);
        if (!mkdtemp(dir))
            exit(2);
        for (int i = 0; i < 512 * 384 * 4; i++)
            src[i] = (i & 3) == 3 ? 255 : (uint8_t)(i * 13 >> 3);
        art_scaled_make(dir, "g", 0x1234, src, out, 218, 163);
        snprintf(path, sizeof path, "%s/g.218x163", dir);
        struct stat st;
        check(stat(path, &st) == 0 && st.st_size > 218 * 163 * 4, "kept: the file written");
        memset(again, 0, 218 * 163 * 4);
        check(art_scaled_read(dir, "g", 0x1234, again, 218, 163) && !memcmp(out, again, 218 * 163 * 4),
              "kept: read back the same");
        check(!art_scaled_read(dir, "g", 0x1235, again, 218, 163), "kept: another picture's hash refused");
        check(!art_scaled_read(dir, "g", 0x1234, again, 219, 163), "kept: another size refused");
        unlink(path);
        art_scaled_make(dir, "g", 0, src, again, 218, 163);
        check(stat(path, &st) != 0 && !memcmp(out, again, 218 * 163 * 4), "hash 0: made, not kept");
        rmdir(dir);
        free(again);
    }
    free(src), free(out);
    if (!bad)
        printf("scaletest: all checks passed\n");
    return bad;
}
