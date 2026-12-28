#include "common.h"
#include "cglp.h"
#include "machineDependent.h"

static SDL_Surface *view;
static Uint8 border;

void md_initView(int w, int h) {
    SDL_FreeSurface(view);
    view = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGB888);
    if (!view) videoError();
    makeTexture(w, h);
    SDL_RenderSetLogicalSize(renderer, w, h);
}

static Uint32 rgb(Uint8 r, Uint8 g, Uint8 b) {
    return ((Uint32)r << 16) | (g << 8) | b;
}

void md_clearScreen(Uint8 r, Uint8 g, Uint8 b) {
    border = r; // The library supplies a gray background.
}

void md_clearView(Uint8 r, Uint8 g, Uint8 b) {
    SDL_FillRect(view, NULL, rgb(r, g, b));
}

void md_drawRect(float x, float y, float w, float h, Uint8 r, Uint8 g, Uint8 b) {
    SDL_Rect rect = {floorf(x), floorf(y), floorf(w), floorf(h)};
    SDL_FillRect(view, &rect, rgb(r, g, b));
}

void md_drawCharacter(Uint8 grid[6][6][3], float x, float y, int hash) {
    int left = floorf(x), top = floorf(y);
    for (int j = 0; j < 6; j++) {
        int row = top + j;
        if (row < 0 || row >= view->h) continue;
        Uint32 *pixels = (Uint32 *)((Uint8 *)view->pixels + row * view->pitch);
        for (int i = 0; i < 6; i++) {
            Uint8 *p = grid[j][i];
            Uint32 value = rgb(p[0], p[1], p[2]);
            int col = left + i;
            if (value && col >= 0 && col < view->w) pixels[col] = value;
        }
    }
}

void md_consoleLog(char *s) { SDL_Log("%s", s); }

static void present(void) {
    if (SDL_UpdateTexture(texture, NULL, view->pixels, view->pitch) < 0) videoError();
    SDL_SetRenderDrawColor(renderer, border, border, border, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    if (pauseGame) {
        SDL_Rect bar = {view->w / 2 - 5, view->h / 2 - 8, 3, 16};
        SDL_SetRenderDrawColor(renderer, 255, 110, 0, 255);
        SDL_RenderFillRect(renderer, &bar);
        bar.x += 7;
        SDL_RenderFillRect(renderer, &bar);
    }
    SDL_RenderPresent(renderer);
}

// Scheduled square waves. Use the same sample clock for scheduling and mixing.
enum { RATE = 48000, VOICES = 64 };
typedef struct {
    Uint64 begin, end;
    Uint32 phase, step;
} Voice;
static Voice voices[VOICES];
static Uint64 clockSamples;
static SDL_AudioDeviceID device;

static void mix(void *unused, Uint8 *stream, int bytes) {
    Sint16 *out = (Sint16 *)stream;
    int count = bytes / sizeof(*out);
    SDL_memset(stream, 0, bytes);
    for (int i = 0; i < VOICES; ++i) {
        Voice *v = &voices[i];
        if (v->end <= clockSamples || v->begin >= clockSamples + count) continue;
        int first = v->begin > clockSamples ? (int)(v->begin - clockSamples) : 0;
        for (int j = first; j < count && clockSamples + j < v->end; ++j) {
            int value = out[j] + ((v->phase >> 31) ? 1400 : -1400);
            out[j] = SDL_clamp(value, -32768, 32767);
            v->phase += v->step;
        }
    }
    clockSamples += count;
}

void md_playTone(float freq, float duration, float when) {
    if (!device || freq <= 0 || duration <= 0) return;
    SDL_LockAudioDevice(device);
    for (int i = 0; i < VOICES; i++) {
        if (voices[i].end > clockSamples) continue;
        Uint64 start = when > 0 ? (Uint64)(when * RATE) : 0;
        if (start < clockSamples) start = clockSamples;
        voices[i] = (Voice){start, start + (Uint64)(duration * RATE),
                            0, (Uint32)(fminf(freq, RATE / 2) * (4294967296.0 / RATE))};
        break;
    }
    SDL_UnlockAudioDevice(device);
}

void md_stopTone(void) {
    if (!device) return;
    SDL_LockAudioDevice(device);
    SDL_memset(voices, 0, sizeof voices);
    SDL_UnlockAudioDevice(device);
}

float md_getAudioTime(void) {
    if (!device) return SDL_GetTicks() * .001f;
    SDL_LockAudioDevice(device);
    Uint64 t = clockSamples;
    SDL_UnlockAudioDevice(device);
    return (float)t / RATE;
}

int main(int argc, char **argv) {
    openVideo("Crisp Games", argc > 1 && !strcmp(argv[1], "-window"));
    SDL_AudioSpec spec = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1,
                          .samples = 512, .callback = mix};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
        device = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
    if (device) SDL_PauseAudioDevice(device, 0);
    else SDL_Log("Audio unavailable: %s", SDL_GetError());
    initGame();
    Uint64 hz = SDL_GetPerformanceFrequency(), next = SDL_GetPerformanceCounter();
    while (!quit) {
        readInput();
        if (backEdge) {
            if (isInMenu) break;
            goToMenu();
            pauseGame = 0;
        } else if (startEdge && !isInMenu) {
            pauseGame = !pauseGame;
        }
        if (device && (backEdge || startEdge)) SDL_PauseAudioDevice(device, pauseGame);
        if (!pauseGame) {
            setButtonState(axisX < -.2f, axisX > .2f, axisY < -.2f, axisY > .2f, actionB, actionA);
            updateFrame();
        }
        present();
        next += hz / FPS;
        Uint64 now = SDL_GetPerformanceCounter();
        if (now < next) SDL_Delay((next - now) * 1000 / hz);
        else if (now - next > hz / 10) next = now;
    }
    saveRecords();
    if (device) SDL_CloseAudioDevice(device);
    SDL_FreeSurface(view);
    closeVideo();
    SDL_Quit();
    return 0;
}
