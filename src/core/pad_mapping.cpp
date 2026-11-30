#include "core/pad_mapping.hpp"

#include <algorithm>

namespace ts2 {
namespace {

int axisFromButtons(uint32_t buttons, uint32_t positive, uint32_t negative) {
    if (buttons & positive) return kStickFull;
    if (buttons & negative) return -kStickFull;
    return 0;
}

int axisFromStick(float value) {
    return std::clamp(static_cast<int>(value * kStickFull), -kStickFull, kStickFull);
}

}  // namespace

PadState padStateFromButtons(uint32_t buttons) {
    PadState state;
    state.buttons = static_cast<uint16_t>(buttons);
    state.stickX = axisFromButtons(buttons, gameinput::kRight, gameinput::kLeft);
    state.stickY = axisFromButtons(buttons, gameinput::kUp, gameinput::kDown);
    return state;
}

PadState padStateFrom(uint32_t buttons, float stickX, float stickY) {
    PadState state = padStateFromButtons(buttons);
    const int x = axisFromStick(stickX), y = axisFromStick(-stickY);
    if (x > kStickThreshold || x < -kStickThreshold) {
        state.stickX = x;
        state.buttons |= static_cast<uint16_t>(x > 0 ? gameinput::kRight : gameinput::kLeft);
    }
    if (y > kStickThreshold || y < -kStickThreshold) {
        state.stickY = y;
        state.buttons |= static_cast<uint16_t>(y > 0 ? gameinput::kUp : gameinput::kDown);
    }
    return state;
}

}  // namespace ts2
