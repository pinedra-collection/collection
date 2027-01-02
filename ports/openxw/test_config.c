#include "../config/gamecfg.c"
#include <assert.h>

int main(void)
{
    int w, h;
    assert(gamecfg_read(".", "openxw", 0, &w, &h) == 0);
    FILE *f = fopen("user/config.yaml", "wb");
    assert(f);
    fputs("other:\r\n  output_height: 600\r\npinedra:\r\n  modern: true\r\n"
          "  output_height: 1080 # saved\r\nvideo:\r\n  output_height: 720\r\n", f);
    assert(!fclose(f));
    assert(gamecfg_read(".", "openxw", 2, &w, &h) == 1 && w == 1440 && h == 1080);
    assert(gamecfg_write(".", "openxw", 0, 1280, 720) == -1);
    int heights[] = { 540, 600, 720, 960, 1080, 480 };
    for (int i = 0; i < N(heights); i++) {
        int y = heights[i], x = y * 4 / 3;
        assert(gamecfg_write(".", "openxw", 1, x, y) == 1);
        assert(gamecfg_read(".", "openxw", 0, &w, &h) == 1 && w == x && h == y);
    }
    size_t len;
    char *buf = load("user/config.yaml", &len);
    assert(buf && !strcmp(buf, "other:\r\n  output_height: 600\r\npinedra:\r\n  modern: true\r\n"
                               "  output_height: 480 # saved\r\nvideo:\r\n  output_height: 720\r\n"));
    free(buf);
    return 0;
}
