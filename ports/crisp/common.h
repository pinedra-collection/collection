#pragma once
#include <SDL.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_Joystick *pad;
static int pauseGame, startEdge, backEdge, quit;
static const Uint8 *keys;
static float axisX, axisY;
static int actionA, actionB;

static void videoError(void) {
    fprintf(stderr, "SDL video: %s\n", SDL_GetError());
    exit(1);
}

static void openVideo(const char *title, int windowed) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) < 0) videoError();
    window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        640, 480, windowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!window) videoError();
    const char *sync = SDL_getenv("PND_VSYNC");
    renderer = SDL_CreateRenderer(window, -1,
        sync && !strcmp(sync, "0") ? 0 : SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer) videoError();
    SDL_ShowCursor(SDL_DISABLE);
}

static void makeTexture(int width, int height) {
    if (texture) SDL_DestroyTexture(texture);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888,
        SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!texture) videoError();
}

static void closeVideo(void) {
    if (pad) SDL_JoystickClose(pad);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
}

static void readInput(void) {
    static int startWasDown, backWasDown;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) quit = 1;
    }
    if (pad && !SDL_JoystickGetAttached(pad)) {
        SDL_JoystickClose(pad);
        pad = NULL;
    }
    if (!pad && SDL_NumJoysticks()) pad = SDL_JoystickOpen(0);
    keys = SDL_GetKeyboardState(NULL);
    int hat = pad ? SDL_JoystickGetHat(pad, 0) : 0;
    int x = !!(keys[SDL_SCANCODE_RIGHT] || (hat & SDL_HAT_RIGHT))
          - !!(keys[SDL_SCANCODE_LEFT] || (hat & SDL_HAT_LEFT));
    int y = !!(keys[SDL_SCANCODE_DOWN] || (hat & SDL_HAT_DOWN))
          - !!(keys[SDL_SCANCODE_UP] || (hat & SDL_HAT_UP));
    axisX = x;
    axisY = y;
    if (pad && !x && !y) {
        axisX = SDL_JoystickGetAxis(pad, 0) / 32768.f;
        axisY = SDL_JoystickGetAxis(pad, 1) / 32768.f;
    }
    float r = sqrtf(axisX * axisX + axisY * axisY);
    float v = r > .15f ? (fminf(r, 1) - .15f) / .85f : 0;
    float scale = r ? v * v / r : 0;
    axisX *= scale;
    axisY *= scale;
    actionA = keys[SDL_SCANCODE_Z] || keys[SDL_SCANCODE_RETURN] || (pad && SDL_JoystickGetButton(pad, 0));
    actionB = keys[SDL_SCANCODE_X] || (pad && SDL_JoystickGetButton(pad, 1));
    int start = keys[SDL_SCANCODE_P] || (pad && SDL_JoystickGetButton(pad, 7));
    int back = keys[SDL_SCANCODE_ESCAPE] || (pad && SDL_JoystickGetButton(pad, 6));
    startEdge = start && !startWasDown;
    backEdge = back && !backWasDown;
    startWasDown = start;
    backWasDown = back;
}
