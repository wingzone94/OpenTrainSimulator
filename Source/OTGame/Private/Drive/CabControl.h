#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ot::game {
enum class CabMode : uint8_t { Normal, Zoom, Clear };

// Button edges only. A deliberate vertical flick is a second, latched input.
// Duplicated keyboard/gamepad edges in one frame must not skip a view.
struct CabControl {
    CabMode mode = CabMode::Normal;
    float yaw = 0.f;
    bool armed = true;

    void resetLook() { yaw = 0.f; armed = false; }
    bool update(bool keyboard, bool thumb, float x, float y, float dt) {
        if (std::abs(y) < .32f) armed = true;
        const bool flick = armed && std::abs(y) > .80f && std::abs(x) < .45f;
        if (keyboard || thumb || flick) {
            const int step = !keyboard && !thumb && y < 0.f ? 2 : 1;
            mode = static_cast<CabMode>((int(mode) + step) % 3);
            resetLook();
            return true;
        }
        const float amount = std::clamp((std::abs(x) - .19f) / .81f, 0.f, 1.f);
        const float target = (mode == CabMode::Zoom ? 22.f : 46.f) * std::copysign(amount * amount, x);
        yaw += (target - yaw) * (1.f - std::exp(-12.f * std::clamp(dt, 0.f, .1f)));
        return false;
    }
};
} // namespace ot::game
