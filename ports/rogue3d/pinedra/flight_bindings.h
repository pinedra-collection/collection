#pragma once

#include <SDL.h>
#include <array>
#include <cstdio>
#include <utility>

namespace gog {

struct FlightBindings {
    struct Action {
        const char *label;
        unsigned long long bit;
        bool tap;
    };

    static constexpr Action actions[] = {
        {"LASERS",       1ull << 13, false},
        {"SECONDARY",    1ull << 14, false},
        {"THRUST",       1ull << 12, false},
        {"BRAKE",        1ull << 9,  false},
        {"ROLL",         1ull << 16, false},
        {"SPECIAL",      1ull << 17, false},
        {"CAMERA",       1ull << 1,  true},
        {"COCKPIT",      1ull << 33, true},
    };

    static constexpr int count = std::size(actions);
    static constexpr int unbound = SDL_CONTROLLER_BUTTON_INVALID;
    static constexpr const char *file = "mister-controls.cfg";
    using Map = std::array<int, count>;

    Map keys = {SDL_SCANCODE_SPACE, SDL_SCANCODE_X, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_LCTRL,
                SDL_SCANCODE_R, SDL_SCANCODE_F, SDL_SCANCODE_C, SDL_SCANCODE_0};
    Map buttons = {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
                   SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y,
                   unbound, unbound};

    static const char *button_name(int code) {
        switch (code) {
            case SDL_CONTROLLER_BUTTON_A: return "A";
            case SDL_CONTROLLER_BUTTON_B: return "B";
            case SDL_CONTROLLER_BUTTON_X: return "X";
            case SDL_CONTROLLER_BUTTON_Y: return "Y";
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return "L1";
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return "R1";
            case SDL_CONTROLLER_BUTTON_LEFTSTICK: return "L3";
            case SDL_CONTROLLER_BUTTON_BACK: return "SELECT";
            case unbound: return "-";
            default: return nullptr;
        }
    }

    static bool allowed(bool pad, int code) {

        if (pad)
            return code != unbound && button_name(code);

        if (code == SDL_SCANCODE_W || code == SDL_SCANCODE_A || code == SDL_SCANCODE_S || code == SDL_SCANCODE_D)
            return false;

        return (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_0) || code == SDL_SCANCODE_SPACE ||
               code == SDL_SCANCODE_LSHIFT || code == SDL_SCANCODE_RSHIFT ||
               code == SDL_SCANCODE_LCTRL || code == SDL_SCANCODE_RCTRL;
    }

    int find(bool pad, int code) const {

        const auto &map = pad ? buttons : keys;

        for (int i = 0; i < count; ++i) {
            if (map[i] == code)
                return i;
        }

        return -1;
    }

    bool assign(int row, bool pad, int code) {

        if (row < 0 || row >= count || !allowed(pad, code))
            return false;

        auto &map = pad ? buttons : keys;
        const int other = find(pad, code);

        if (other >= 0)
            std::swap(map[row], map[other]);
        else
            map[row] = code;

        return true;
    }

    bool load() {

        FILE *in = std::fopen(file, "r");

        if (!in)
            return false;

        FlightBindings next;
        bool valid = true;

        for (int i = 0; i < count && valid; ++i) {
            int &key = next.keys[i];
            int &button = next.buttons[i];
            valid = std::fscanf(in, "%6d %6d", &key, &button) == 2 &&
                    allowed(false, key) && next.find(false, key) == i &&
                    (button == unbound || (allowed(true, button) && next.find(true, button) == i));
        }

        std::fclose(in);

        if (valid)
            *this = next;

        return valid;
    }

    bool save() const {

        constexpr const char *tmp = "mister-controls.cfg.tmp";
        FILE *out = std::fopen(tmp, "w");

        if (!out)
            return false;

        bool ok = true;

        for (int i = 0; i < count; ++i) {
            if (std::fprintf(out, "%d %d\n", keys[i], buttons[i]) < 0)
                ok = false;
        }

        return std::fclose(out) == 0 && ok && std::rename(tmp, file) == 0;
    }
};

}
