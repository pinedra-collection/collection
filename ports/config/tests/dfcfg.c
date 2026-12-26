#include "../gamecfg.c"
#include <assert.h>

int main(int argc, char **argv)
{
    const char *id = argc > 1 ? argv[1] : "darkforces";
    int w, h;
    assert(gamecfg_read(".", id, 0, &w, &h) == 1 && w == 800 && h == 600);
    for (int i = 0; i < N(DF_MODES); i++) {
        assert(gamecfg_write(".", id, 0, DF_MODES[i][0], DF_MODES[i][1]) == 1);
        assert(gamecfg_read(".", id, 0, &w, &h) == 1);
        assert(w == DF_MODES[i][0] && h == DF_MODES[i][1]);
    }
    assert(gamecfg_write(".", id, 0, 123, 123) == -1);
    return 0;
}
