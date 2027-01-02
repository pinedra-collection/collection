#include "options.h"
#include "pinedra_gl.h"
#include "hud_font.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace mister {

static constexpr char config[] = "mister-video.cfg";
static constexpr char temporary[] = "mister-video.cfg.tmp";
static constexpr char format[] = "distance=%u\nfog=%u\nfilter=%u\nprofile=%u\nresolution=%u\nmipmaps=%u\nmsaa=%u\naspect=%u\nmouse=%u\n"
                                 "invert_mouse_y=%u\ninvert_pad_y=%u\ninvert_keyboard_y=%u\nbloom=%u\nlasers=%u\nreticle=%u\n";
static std::atomic<bool> save_failed;

void load_options()
{

    FILE *file = fopen(config, "r");

    if (!file)
    {
        return;
    }

    unsigned d, f, t, p, r = 0, m = 1, a = 1, aspect = 0, mouse = 2;
    unsigned mouse_y = 0, pad_y = 0, keyboard_y = 0, bloom = 1, lasers = 1, reticle = 1;
    const int fields = fscanf(file, format, &d, &f, &t, &p, &r, &m, &a, &aspect, &mouse,
                              &mouse_y, &pad_y, &keyboard_y, &bloom, &lasers, &reticle);
    fclose(file);

    if (fields == 4 && f <= 2) {
        constexpr unsigned original[] = {Normal, Late, Off};
        f = original[f];
    } else if (fields < 6)
    {
        return;
    }

    if (d < distance_count && f <= Off && t <= 1 && p <= 2 && mode_index(aspect, r) >= 0 && m <= 2 && a <= 1 && mouse <= 3)
    {
        options.store({d, f, t, p, r, m, a, aspect, mouse, mouse_y == 1, pad_y == 1, keyboard_y == 1,
                       bloom <= 2 ? bloom : 1, lasers != 0, reticle != 0});
    }
}

static bool save(Options v)
{

    FILE *file = fopen(temporary, "w");

    if (!file)
    {
        return false;
    }

    const int n = fprintf(file, format, unsigned(v.distance), unsigned(v.fog), unsigned(v.filter),
                          unsigned(v.profile), unsigned(v.resolution), unsigned(v.mipmaps), unsigned(v.msaa), unsigned(v.aspect), unsigned(v.mouse),
                          unsigned(v.invert_mouse), unsigned(v.invert_pad), unsigned(v.invert_keyboard), unsigned(v.bloom),
                          unsigned(v.cool_lasers), unsigned(v.sharp_reticle));

    return fclose(file) == 0 && n > 0 && rename(temporary, config) == 0;
}

bool save_options(Options v) {

    options.store(v);
    const bool saved = save(v);
    save_failed = !saved;

    return saved;
}

bool handle(Action action)
{

    const int row = selected.load();
    Options v = options.load();

    if (action == Action::Stats) {
        v.profile = (v.profile + 1) % 3;
    } else if (action == Action::CycleFog) {
        v.fog = (v.fog + 1) % (Off + 1);
    } else if (row < 0) {
        if (action == Action::Menu) selected = Distance;

        return action == Action::Menu;
    } else if (action == Action::Back || action == Action::Menu) {
        selected = -1;

        return true;
    } else if (action == Action::Up || action == Action::Down) {
        selected = (row + (action == Action::Up ? Count - 1 : 1)) % Count;

        return true;
    } else if (action == Action::Reset) {
        const auto previous = v;
        v = {};
        v.mouse = previous.mouse;
        v.invert_mouse = previous.invert_mouse;
        v.invert_pad = previous.invert_pad;
        v.invert_keyboard = previous.invert_keyboard;
    } else if (action == Action::Left || action == Action::Right) {
        const int delta = action == Action::Left ? -1 : 1;

        switch (row) {
            case Distance:
                v.distance = (v.distance + delta + distance_count) % distance_count;
                break;
            case Fog:
                v.fog = (v.fog + delta + Off + 1) % (Off + 1);
                break;
            case Filter:
                v.filter ^= 1;
                break;
            case Mipmaps:
                v.mipmaps = (v.mipmaps + delta + 3) % 3;
                break;
            case Aspect: {
                const unsigned aspect = (v.aspect + delta + aspect_count) % aspect_count;
                const int height = v.mode().height;
                int nearest = 10000;
                for (auto m : modes) {
                    if (m.aspect == aspect && std::abs(m.height - height) < nearest) {
                        nearest = std::abs(m.height - height);
                        v.set_mode(m);
                    }
                }
                break;
            }
            case Resolution:
                v.set_mode(modes[(mode_index(v.aspect, v.resolution) + delta + mode_count) % mode_count]);
                break;
            case Antialias:
                v.msaa ^= 1;
                break;
            case Bloom:
                v.bloom = (v.bloom + delta + 3) % 3;
                break;
            case Lasers:
                v.cool_lasers ^= 1;
                break;
            case Reticle:
                v.sharp_reticle ^= 1;
                break;
            case Profile:
                v.profile = (v.profile + delta + 3) % 3;
                break;
        }
    } else {
        return true;
    }

    save_options(v);

    return true;
}

static GLuint font;

static void bind_font()
{

    if (font) {
        glBindTexture(GL_TEXTURE_2D, font);

        return;
    }

    static unsigned char pixels[HUD_FONT_W * HUD_FONT_H];
    size_t index = 0;

    for (size_t i = 0; i + 1 < sizeof hud_font_rle; i += 2)
    {
        const size_t count = hud_font_rle[i];
        if (index + count > sizeof pixels) break;
        memset(pixels + index, hud_font_rle[i + 1], count);
        index += count;
    }

    glGenTextures(1, &font);
    glBindTexture(GL_TEXTURE_2D, font);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, HUD_FONT_W, HUD_FONT_H, 0, GL_ALPHA, GL_UNSIGNED_BYTE, pixels);
}

static void color(unsigned rgb, unsigned alpha = 255) {

    glColor4ub(rgb >> 16, rgb >> 8, rgb, alpha);
}

static void box(int x, int y, int w, int h, unsigned rgb, int a = 255) {

    color(rgb, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

static void text(float x, float y, float scale, unsigned rgb, const char *s)
{

    color(rgb);
    glBegin(GL_QUADS);

    for (; *s; ++s) {
        const auto &g = hud_glyph[*s - 32];
        const float left = x + g.xo * scale;
        const float top = y + g.yo * scale;
        const float right = left + g.w * scale;
        const float bottom = top + g.h * scale;
        const float u = g.x / float(HUD_FONT_W);
        const float v = g.y / float(HUD_FONT_H);
        const float u1 = (g.x + g.w) / float(HUD_FONT_W);
        const float v1 = (g.y + g.h) / float(HUD_FONT_H);

        glTexCoord2f(u, v);
        glVertex2f(left, top);
        glTexCoord2f(u1, v);
        glVertex2f(right, top);
        glTexCoord2f(u1, v1);
        glVertex2f(right, bottom);
        glTexCoord2f(u, v1);
        glVertex2f(left, bottom);
        x += g.adv * scale;
    }

    glEnd();
}

void draw_menu(int width, int height)
{

    const int row = selected.load();

    if (row < 0)
    {
        return;
    }

    const Options v = options.load();
    constexpr unsigned gold = 0xffce52;
    constexpr unsigned white = 0xe7f4ff;
    constexpr unsigned ink = 0x091625;
    constexpr unsigned dim = 0x98b7cf;
    constexpr int row_height = 22;
    constexpr const char *labels[] = {"Draw distance", "Fog range", "3D filtering", "Mipmaps", "Aspect ratio",
                                      "Resolution", "Anti-aliasing", "Bloom", "Lasers", "Reticle", "Performance"};
    constexpr const char *glow[] = {"Off", "Normal", "Strong"};
    constexpr const char *distance[] = {"1.0x", "1.1x", "1.2x", "1.3x", "1.5x"};
    constexpr const char *fog[] = {"Full", "Last 50%", "Last 35%", "Last 15%", "Off"};
    constexpr const char *mips[] = {"Off", "Single level", "Blended"};
    constexpr const char *stats[] = {"Off", "Compact", "Detailed"};
    const char *values[] = {distance[v.distance], fog[v.fog], v.filter ? "Nearest" : "Original",
                            mips[v.mipmaps], aspects[v.aspect], v.mode().label, v.msaa ? "2x MSAA" : "Off",
                            glow[v.bloom], v.cool_lasers ? "Cool" : "Normal", v.sharp_reticle ? "Sharp" : "Normal", stats[v.profile]};
    static_assert(sizeof labels / sizeof labels[0] == Count && sizeof values / sizeof values[0] == Count);

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    const int panel = height * 4 / 3;
    glViewport((width-panel)/2, 0, panel, height);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrthof(0, 640, 480, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_FOG);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE1);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
    glDisable(GL_TEXTURE_2D);

    box(84, 43, 472, 394, ink, 240);
    box(84, 43, 472, 4, gold);
    box(108, 106, 424, 1, 0x415572);
    box(108, 116 + row * row_height, 424, row_height, gold);
    box(108, 365, 424, 1, 0x415572);

    bind_font();
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    text(117, 62, 0.88f, gold, "GRAPHICS");
    text(391, 71, 0.47f, dim, "PINEDRA   /   F2");

    for (int i = 0; i < Count; ++i) {
        const int y = 118 + i * row_height;
        text(121, y, 0.62f, row == i ? ink : white, labels[i]);
        text(364, y, 0.62f, row == i ? ink : gold, values[i]);

        if (row == i) {
            text(337, y, 0.6f, ink, "<");
            text(503, y, 0.6f, ink, ">");
        }
    }

    text(119, 378, 0.48f, white, "Arrows   Adjust      R   Reset      Esc / B   Back");
    text(119, 404, 0.44f, dim, save_failed ? "Could not save settings" : "Flight pauses while this menu is open");
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
}

}
