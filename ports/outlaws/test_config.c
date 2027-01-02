#include "../config/gamecfg.c"
#include <assert.h>

int main(void)
{
    int w, h;
    assert(gamecfg_read(".", "outlaws", 0, &w, &h) == 1 && w == 800 && h == 600);
    for (int i = 0; i < N(OUTLAWS_MODES); i++) {
        assert(gamecfg_write(".", "outlaws", 0, OUTLAWS_MODES[i][0], OUTLAWS_MODES[i][1]) == 1);
        assert(gamecfg_read(".", "outlaws", 0, &w, &h) == 1);
        assert(w == OUTLAWS_MODES[i][0] && h == OUTLAWS_MODES[i][1]);
    }
    assert(gamecfg_write(".", "outlaws", 0, 123, 123) == -1);
    return 0;
}
