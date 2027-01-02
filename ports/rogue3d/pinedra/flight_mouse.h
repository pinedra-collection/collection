#pragma once

#include <algorithm>
#include <cmath>

struct FlightMouse {
    float turn = 0;
    float pitch = 0;

    void update(int dx, int dy, float dt, unsigned sensitivity) {
        constexpr float gain[] = {0, 1.f / 1300, 1.f / 800, 1.f / 480};
        if (!sensitivity || sensitivity > 3 || !(dt > 0)) {
            turn = pitch = 0;
            return;
        }

        // Smooth counts per second so turns decay to neutral without a screen edge.
        const float blend = -std::expm1(-dt / .055f);
        const float scale = gain[sensitivity] / dt;
        auto axis = [&](float previous, float delta) {
            const float value = previous + blend * (delta * scale - previous);
            return std::abs(value) < .008f ? 0.f : std::clamp(value, -1.f, 1.f);
        };
        turn = axis(turn, dx);
        pitch = axis(pitch, -float(dy));
    }
};
