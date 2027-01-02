#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>

namespace mister {

enum Row { Distance, Fog, Filter, Mipmaps, Aspect, Resolution, Antialias, Bloom, Lasers, Reticle, Profile, Count };
enum class Action { None, Menu, Back, Up, Down, Left, Right, Reset, Stats, CycleFog };
enum FogMode { Normal, Half, Late, Narrow, Off };
inline constexpr float fog_start[] = {0.0f, 0.5f, 0.65f, 0.85f, -1.0f};
inline constexpr float distances[] = {1.0f, 1.1f, 1.2f, 1.3f, 1.5f};
inline constexpr unsigned distance_count = sizeof(distances) / sizeof(distances[0]);

struct Mode {
    int width;
    int height;
    const char *label;
    unsigned aspect;
    unsigned slot;
};

inline constexpr const char *aspects[] = {"4:3", "16:9", "16:10"};
// The saved slot numbers predate the intermediate 4:3 sizes.
inline constexpr Mode modes[] = {
    {640,480,"640x480",0,0}, {720,540,"720x540",0,4}, {800,600,"800x600",0,5},
    {960,720,"960x720",0,1}, {1024,768,"1024x768",0,6}, {1280,960,"1280x960",0,2},
    {1440,1080,"1440x1080",0,3},
    {640,360,"640x360",1,0}, {960,540,"960x540",1,1}, {1280,720,"1280x720",1,2},
    {1920,1080,"1920x1080",1,3},
    {640,400,"640x400",2,0}, {960,600,"960x600",2,1}, {1280,800,"1280x800",2,2},
    {1600,1000,"1600x1000",2,3}
};
inline constexpr unsigned mode_count = sizeof(modes) / sizeof(modes[0]);
inline constexpr unsigned aspect_count = sizeof(aspects) / sizeof(aspects[0]);

inline constexpr int mode_index(unsigned aspect, unsigned slot) {
    for (unsigned i = 0; i < mode_count; ++i)
        if (modes[i].aspect == aspect && modes[i].slot == slot)
            return i;
    return -1;
}

struct Options {
    unsigned distance : 4 = 0;
    unsigned fog : 4 = Normal;
    unsigned filter : 1 = 0;
    unsigned profile : 4 = 0;
    unsigned resolution : 4 = 0;
    unsigned mipmaps : 4 = 1;
    unsigned msaa : 1 = 1;
    unsigned aspect : 2 = 0;
    unsigned mouse : 2 = 2;
    unsigned invert_mouse : 1 = 0;
    unsigned invert_pad : 1 = 0;
    unsigned invert_keyboard : 1 = 0;
    unsigned bloom : 2 = 1;
    unsigned cool_lasers : 1 = 1;
    unsigned sharp_reticle : 1 = 1;

    float flight_pitch(float mouse_y, float stick_y, int dpad_y, int keyboard_y) const
    {

        const int digital = (invert_keyboard ? -keyboard_y : keyboard_y) + (invert_pad ? -dpad_y : dpad_y);
        const float analog = (invert_mouse ? -mouse_y : mouse_y) + (invert_pad ? -stick_y : stick_y);

        return std::clamp(std::clamp(digital, -1, 1) + analog, -1.f, 1.f);
    }

    Mode mode() const { return modes[mode_index(aspect, resolution)]; }
    void set_mode(Mode m) {
        aspect = m.aspect;
        resolution = m.slot;
    }
};

inline std::atomic<Options> options{Options{}};
static_assert(std::atomic<Options>::is_always_lock_free);
inline std::atomic<int> selected{-1};

void load_options();
bool save_options(Options v);
bool handle(Action action);
void draw_menu(int width, int height);

}
