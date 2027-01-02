#include "../config/gamecfg.c"
#include <assert.h>

int main(void)
{
    int w, h;
    assert(gamecfg_read(".", "rogue3d", 0, &w, &h) == 1 && w == 960 && h == 720);
    assert(gamecfg_write(".", "rogue3d", 0, 1280, 1024) == -1);
    for (int i = 0; i < N(ROGUE3D_MODES); i++) {
        const short *size = ROGUE3D_MODES[i];
        assert(gamecfg_write(".", "rogue3d", 0, size[0], size[1]) == 1);
        assert(gamecfg_read(".", "rogue3d", 0, &w, &h) == 1 && w == size[0] && h == size[1]);
    }
    assert(gamecfg_write(".", "rogue3d", 0, 960, 600) == 1);
    assert(gamecfg_read(".", "rogue3d", 0, &w, &h) == 1 && w == 960 && h == 600);
    assert(gamecfg_write(".", "rogue3d", 0, 1280, 720) == 1);
    assert(gamecfg_read(".", "rogue3d", 0, &w, &h) == 1 && w == 1280 && h == 720);
    return 0;
}
