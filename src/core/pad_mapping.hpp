#pragma once
// The game's controller state: a PlayStation pad's button word and one
// analogue stick. core/pad_layout.hpp turns gamepad inputs into the buttons;
// this turns buttons and a stick position into the state the game reads.

#include <cstdint>

namespace ts2 {

// The button word (kPadNow). Read from the game: the directions (PollInput's
// stick code, 0x414DAF..0x414DE2), Start (a new press pauses, 0x49E273),
// Cross (jump, the title screen's "press jump", 0x438136) and L2 and R2 (turn
// the follow camera, 0x404D43). The other names follow the PlayStation pad's
// bit order [inferred].
namespace gamebits {
inline constexpr uint32_t kSelect = 0x0001, kStart = 0x0008;
inline constexpr uint32_t kUp = 0x0010, kRight = 0x0020, kDown = 0x0040, kLeft = 0x0080;
inline constexpr uint32_t kL2 = 0x0100, kR2 = 0x0200, kL1 = 0x0400, kR1 = 0x0800;
inline constexpr uint32_t kTriangle = 0x1000, kCircle = 0x2000, kCross = 0x4000, kSquare = 0x8000;
inline constexpr uint32_t kDirections = kUp | kRight | kDown | kLeft;
}  // namespace gamebits

// The stick's range, and the deflection past which the game's joystick code
// (PollInput) presses a direction.
inline constexpr int kStickFull = 0x8000;
inline constexpr int kStickThreshold = 0x2BC0;

// One controller as the game reads it: the button word and the stick, x
// positive to the right and y positive up.
struct PadState {
    uint16_t buttons = 0;
    int stickX = 0, stickY = 0;
};

// Builds the state from the pressed buttons and a stick position (-1..1, y
// positive down as gamepads report it). A pressed direction pushes the stick
// fully that way; a stick past the game's threshold presses its directions
// and gives its own deflection, as the game's joystick code does.
PadState padStateFrom(uint32_t buttons, float stickX, float stickY);

// Returns the stick position that direction buttons alone give.
PadState padStateFromButtons(uint32_t buttons);

}  // namespace ts2
