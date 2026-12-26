#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "options.h"
#include "video.h"

extern "C" int pnd_gl_hud(int mode);
extern "C" int pnd_gl_resize(int width, int height);

extern SDL_Window* mister_window;
static SDL_GLContext context;
extern "C" void S30Display_EndFrame() {

    static int previous = -1;
    constexpr int modes[] = {0, 1, 5};
    const int mode = mister::selected < 0 ? modes[mister::options.load().profile] : 0;

    if (previous != mode) {
        pnd_gl_hud(mode);
        previous = mode;
    }

    mister::draw_menu(mister_width, mister_height);
    SDL_GL_SwapWindow(mister_window);

    const auto next = mister::options.load().mode();

    if ((next.width != mister_width || next.height != mister_height) && pnd_gl_resize(next.width, next.height))
    {
        mister_width = next.width;
        mister_height = next.height;
    }
}

extern "C" void mister_open() {
    context = SDL_GL_CreateContext(mister_window);
    const char *vsync = std::getenv("PND_VSYNC");
    if (!context || SDL_GL_SetSwapInterval(!vsync || std::strcmp(vsync, "0") != 0) < 0) {
        fprintf(stderr, "Pinedra GL initialization failed: %s\n", SDL_GetError());
        exit(1);
    }
}
extern "C" void mister_close() {
    SDL_GL_DeleteContext(context);
}
