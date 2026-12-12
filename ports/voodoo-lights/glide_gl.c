/* glide_gl.c - The Glide shim's backend (vl_backend.h) on SDL2 and fixed-function OpenGL 1.x, the ports'
 * runtime: the "pinedra" video driver, its OpenGL context, the core's keyboard and gamepad.
 *
 * One window, of the size -s asks for (be_window_size: on the MiSTer the window is the whole picture),
 * else full screen at the desktop's mode; a GL 1.4 context, double buffered, 16-bit depth, swap
 * interval 1. The triangles go out as client arrays (glDrawArrays, GL_TRIANGLES), batched until the
 * state changes.
 *
 * The original's 800 x 600 screen is a virtual 800 x 600 area, scaled into the window with its 4:3
 * kept (black bars), y up as Glide's GR_ORIGIN_LOWER_LEFT. VL_STRETCH=1 fills the whole window. */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef USE_GLES1
#  include <GLES/gl.h>
#  define ORTHO(l, r, b, t) glOrthof((l), (r), (b), (t), -1.0f, 1.0f)
#else
#  define GL_GLEXT_PROTOTYPES 1
#  include <SDL2/SDL_opengl.h>
#  define ORTHO(l, r, b, t) glOrtho((l), (r), (b), (t), -1.0, 1.0)
#endif

#include "glide.h"
#include "vl_backend.h"

#define VL_GRACE_MS 2000      /* the original ignored input for its first 2 s */
#define BATCH_VERTS 6144      /* multiple of 3 */
#define MAX_TEX 32

static SDL_Window *win;
static int want_w, want_h;   /* -s WxH, 0 x 0 without */
static SDL_GLContext ctx;
static Uint32 opened_at;
static int sdl_up;

static GLfloat b_pos[BATCH_VERTS * 2];
static GLfloat b_tc[BATCH_VERTS * 2];
static GLubyte b_col[BATCH_VERTS * 4];
static int b_n;
static int no_color_array;   /* VL_NO_COLOR_ARRAY=1: glColor4ub per run of same-coloured triangles */

static GLuint gl_tex[MAX_TEX];
static int cur_textured = -1, cur_tex = -2;

static Uint32 fps_t0;
static long fps_frames, fps_tris;

static void gl_check(const char *where)
{
    static int reported = 0;
    GLenum e;
    while ((e = glGetError()) != GL_NO_ERROR)
        if (reported < 20) {
            fprintf(stderr, "glGetError after %s: 0x%04x\n", where, (unsigned)e);
            reported++;
        }
}

static void flush(void)
{
    if (b_n == 0) return;
    glVertexPointer(2, GL_FLOAT, 0, b_pos);
    glTexCoordPointer(2, GL_FLOAT, 0, b_tc);
    if (!no_color_array) {
        glColorPointer(4, GL_UNSIGNED_BYTE, 0, b_col);
        glDrawArrays(GL_TRIANGLES, 0, b_n);
    } else {
        /* VL_NO_COLOR_ARRAY=1, for a driver whose colour arrays go wrong: glColor per draw, each
         * triangle in its first vertex's colour, so the star lines lose their fade. Slower. */
        int i = 0;
        while (i < b_n) {
            const GLubyte *c = &b_col[i * 4];
            int j = i + 3;
            while (j < b_n && !memcmp(&b_col[j * 4], c, 4)) j += 3;
            glColor4ub(c[0], c[1], c[2], c[3]);
            glDrawArrays(GL_TRIANGLES, i, j - i);
            i = j;
        }
    }
    fps_tris += b_n / 3;
    b_n = 0;
}

static void open_joystick(int i)
{
    if (SDL_IsGameController(i)) {
        if (SDL_GameControllerOpen(i)) return;
    }
    SDL_JoystickOpen(i);   /* plain joysticks still send SDL_JOYBUTTONDOWN */
}

void be_window_size(int w, int h)
{
    want_w = w;
    want_h = h;
}

int be_open(void)
{
    int w = 640, h = 480, vx, vy, vw, vh, i;
    Uint32 flags = SDL_WINDOW_OPENGL;
    SDL_DisplayMode dm;
    const char *stretch = getenv("VL_STRETCH");

    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 0;
    }
    sdl_up = 1;
    printf("SDL video driver: %s\n", SDL_GetCurrentVideoDriver());

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);

    if (want_w > 0 && want_h > 0) {
        w = want_w; h = want_h;
    } else if (SDL_GetDesktopDisplayMode(0, &dm) == 0 && dm.w > 0 && dm.h > 0) {
        w = dm.w; h = dm.h;
        flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    } else {
        fprintf(stderr, "No display mode (%s); using %dx%d\n", SDL_GetError(), w, h);
    }
    win = SDL_CreateWindow("Voodoo Lights", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           w, h, flags);
    if (!win) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); return 0; }
    ctx = SDL_GL_CreateContext(win);
    if (!ctx) { fprintf(stderr, "SDL_GL_CreateContext: %s\n", SDL_GetError()); return 0; }
    SDL_GL_MakeCurrent(win, ctx);
    if (SDL_GL_SetSwapInterval(1) != 0)
        fprintf(stderr, "SDL_GL_SetSwapInterval: %s\n", SDL_GetError());
    SDL_ShowCursor(SDL_DISABLE);

    SDL_GL_GetDrawableSize(win, &w, &h);
    printf("GL_VENDOR:   %s\n", (const char *)glGetString(GL_VENDOR));
    printf("GL_RENDERER: %s\n", (const char *)glGetString(GL_RENDERER));
    printf("GL_VERSION:  %s\n", (const char *)glGetString(GL_VERSION));

    /* 800x600 virtual screen: letterbox/pillarbox to keep 4:3 */
    if (stretch && *stretch && *stretch != '0') {
        vx = vy = 0; vw = w; vh = h;
    } else if (w * VL_VIRTUAL_H > h * VL_VIRTUAL_W) {     /* wider than 4:3 */
        vh = h; vw = h * VL_VIRTUAL_W / VL_VIRTUAL_H; vx = (w - vw) / 2; vy = 0;
    } else {
        vw = w; vh = w * VL_VIRTUAL_H / VL_VIRTUAL_W; vx = 0; vy = (h - vh) / 2;
    }
    printf("Drawable %dx%d, 800x600 mapped to %dx%d at (%d,%d)\n", w, h, vw, vh, vx, vy);
    fflush(stdout);

    for (i = 0; i < SDL_NumJoysticks(); i++) open_joystick(i);

    glViewport(vx, vy, vw, vh);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    ORTHO(0, VL_VIRTUAL_W, 0, VL_VIRTUAL_H);       /* y up: GR_ORIGIN_LOWER_LEFT */
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ZERO);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    no_color_array = getenv("VL_NO_COLOR_ARRAY") && *getenv("VL_NO_COLOR_ARRAY") != '0';
    if (!no_color_array) glEnableClientState(GL_COLOR_ARRAY);

    /* both buffers black (the bars outside the viewport stay black) */
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    SDL_GL_SwapWindow(win);
    glClear(GL_COLOR_BUFFER_BIT);
    gl_check("setup");

    cur_textured = -1;
    cur_tex = -2;
    opened_at = fps_t0 = SDL_GetTicks();
    return 1;
}

void be_close(void)
{
    flush();
    if (ctx) { SDL_GL_DeleteContext(ctx); ctx = NULL; }
    if (win) { SDL_DestroyWindow(win); win = NULL; }
    if (sdl_up) { SDL_Quit(); sdl_up = 0; }
}

static GLenum blend_factor(int f, int is_dst)
{
    switch (f) {
    case GR_BLEND_ZERO:                return GL_ZERO;
    case GR_BLEND_ONE:                 return GL_ONE;
    case GR_BLEND_SRC_ALPHA:           return GL_SRC_ALPHA;
    case GR_BLEND_ONE_MINUS_SRC_ALPHA: return GL_ONE_MINUS_SRC_ALPHA;
    case GR_BLEND_DST_ALPHA:           return GL_DST_ALPHA;
    case GR_BLEND_ONE_MINUS_DST_ALPHA: return GL_ONE_MINUS_DST_ALPHA;
    case 0x2: return is_dst ? GL_SRC_COLOR : GL_DST_COLOR;                     /* GR_BLEND_SRC/DST_COLOR */
    case 0x6: return is_dst ? GL_ONE_MINUS_SRC_COLOR : GL_ONE_MINUS_DST_COLOR; /* ONE_MINUS_..._COLOR */
    case GR_BLEND_ALPHA_SATURATE:      return GL_SRC_ALPHA_SATURATE;
    default:                           return is_dst ? GL_ZERO : GL_ONE;
    }
}

void be_set_state(const VLState *s)
{
    flush();
    if (s->textured != cur_textured) {
        if (s->textured) glEnable(GL_TEXTURE_2D);
        else glDisable(GL_TEXTURE_2D);
        cur_textured = s->textured;
    }
    if (s->tex != cur_tex) {
        if (s->tex >= 0 && s->tex < MAX_TEX) glBindTexture(GL_TEXTURE_2D, gl_tex[s->tex]);
        cur_tex = s->tex;
    }
    glBlendFunc(blend_factor(s->blend_src, 0), blend_factor(s->blend_dst, 1));
}

static void put(const VLVert *v)
{
    b_pos[b_n * 2] = v->x;
    b_pos[b_n * 2 + 1] = v->y;
    b_tc[b_n * 2] = v->s;
    b_tc[b_n * 2 + 1] = v->t;
    b_col[b_n * 4] = v->r;
    b_col[b_n * 4 + 1] = v->g;
    b_col[b_n * 4 + 2] = v->b;
    b_col[b_n * 4 + 3] = v->a;
    b_n++;
}

void be_triangle(const VLVert *a, const VLVert *b, const VLVert *c)
{
    if (b_n + 3 > BATCH_VERTS) flush();
    put(a); put(b); put(c);
}

void be_clear(uint8_t r, uint8_t g, uint8_t b)
{
    flush();
    glClearColor(r / 255.0f, g / 255.0f, b / 255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void be_color_mask(int rgb, int alpha)
{
    flush();
    glColorMask(rgb ? GL_TRUE : GL_FALSE, rgb ? GL_TRUE : GL_FALSE,
                rgb ? GL_TRUE : GL_FALSE, alpha ? GL_TRUE : GL_FALSE);
}

void be_swap(void)
{
    Uint32 now;
    flush();
    SDL_GL_SwapWindow(win);
    gl_check("frame");
    fps_frames++;
    now = SDL_GetTicks();
    if (now - fps_t0 >= 10000) {
        printf("fps %.1f, triangles/frame %.0f\n", fps_frames * 1000.0 / (now - fps_t0),
               fps_frames ? (double)fps_tris / fps_frames : 0.0);
        fflush(stdout);
        fps_t0 = now; fps_frames = 0; fps_tris = 0;
    }
}

void be_tex_upload(int id, int w, int h, int nlevels, uint8_t *const levels[])
{
    int i;
    if (id < 0 || id >= MAX_TEX) return;
    flush();
    if (!gl_tex[id]) glGenTextures(1, &gl_tex[id]);
    glBindTexture(GL_TEXTURE_2D, gl_tex[id]);
    /* guTexAllocateMemory in tex.c: wrap, bilinear, GR_MIPMAP_NEAREST */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    nlevels > 1 ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR);
    for (i = 0; i < nlevels; i++) {
        int lw = w >> i, lh = h >> i;
        if (lw < 1) lw = 1;
        if (lh < 1) lh = 1;
        glTexImage2D(GL_TEXTURE_2D, i, GL_RGBA, lw, lh, 0, GL_RGBA, GL_UNSIGNED_BYTE, levels[i]);
    }
    gl_check("glTexImage2D");
    printf("texture %d: %dx%d, %d mip level%s\n", id, w, h, nlevels, nlevels == 1 ? "" : "s");
    /* restore the binding the shim believes is current */
    if (cur_tex >= 0 && cur_tex < MAX_TEX) glBindTexture(GL_TEXTURE_2D, gl_tex[cur_tex]);
}

void be_tex_free(int id)
{
    if (id < 0 || id >= MAX_TEX || !gl_tex[id]) return;
    glDeleteTextures(1, &gl_tex[id]);
    gl_tex[id] = 0;
}

/* ---- platform ---- */

uint32_t plat_ticks_ms(void) { return SDL_GetTicks(); }
void plat_delay(uint32_t ms) { SDL_Delay(ms); }

int plat_should_quit(void)
{
    SDL_Event ev;
    int quit = 0;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_QUIT:
            quit = 1;
            break;
        case SDL_JOYDEVICEADDED:
            open_joystick(ev.jdevice.which);
            break;
        case SDL_KEYDOWN:
            if (ev.key.repeat) break;
            /* fall through */
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_JOYBUTTONDOWN:
        case SDL_MOUSEBUTTONDOWN:
            if (SDL_GetTicks() - opened_at >= VL_GRACE_MS) quit = 1;
            break;
        default:
            break;
        }
    }
    return quit;
}

void plat_report(long frames, FILE *out)
{
    fprintf(out, "%ld frames\n", frames);
    vl_stats_print(out);
}
