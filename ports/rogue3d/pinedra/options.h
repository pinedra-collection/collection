#pragma once

#include <atomic>
#include <cstdint>

namespace mister {

enum Row { Distance, Fog, Filter, Mipmaps, Aspect, Resolution, Antialias, Profile, Count };
enum class Action { None, Menu, Back, Up, Down, Left, Right, Reset, Stats, CycleFog };
enum FogMode { Normal, Half, Late, Narrow, Off };
inline constexpr float fog_start[] = {0.0f, 0.5f, 0.65f, 0.85f, -1.0f};
inline constexpr float distances[] = {1.0f, 1.1f, 1.2f, 1.3f, 1.5f};
inline constexpr unsigned distance_count = sizeof(distances) / sizeof(distances[0]);

struct Mode {
    int width;
    int height;
    const char *label;
};

inline constexpr const char *aspects[] = {"4:3", "16:9", "16:10"};
inline constexpr Mode modes[][4] = {
    {{640,480,"640x480"}, {960,720,"960x720"}, {1280,960,"1280x960"}, {1440,1080,"1440x1080"}},
    {{640,360,"640x360"}, {960,540,"960x540"}, {1280,720,"1280x720"}, {1920,1080,"1920x1080"}},
    {{640,400,"640x400"}, {960,600,"960x600"}, {1280,800,"1280x800"}, {1600,1000,"1600x1000"}}
};
inline constexpr unsigned mode_count = sizeof(modes[0]) / sizeof(modes[0][0]);
inline constexpr unsigned aspect_count = sizeof(modes) / sizeof(modes[0]);

struct Options {
    unsigned distance : 4 = 0;
    unsigned fog : 4 = Normal;
    unsigned filter : 4 = 0;
    unsigned profile : 4 = 0;
    unsigned resolution : 4 = 0;
    unsigned mipmaps : 4 = 1;
    unsigned msaa : 4 = 1;
    unsigned aspect : 4 = 0;

    Mode mode() const { return modes[aspect][resolution]; }
};

inline std::atomic<Options> options{Options{}};
static_assert(std::atomic<Options>::is_always_lock_free);
inline std::atomic<int> selected{-1};

void load_options();
bool handle(Action action);
void draw_menu(int width, int height);

}
