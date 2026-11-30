#pragma once
// The game's controller state: a PlayStation pad's button word and one
// analogue stick. core/pad_layout.hpp turns gamepad inputs into the buttons;
// this turns buttons and a stick position into the state the game reads.

#include <cstdint>

namespace ts2 {

// The game's inputs: the bits of its button word (kPadNow), one per control,
// named as its control configuration names them (table 0x500E58: bit, name). Select (0x0001) has no name there; the
// game's keys give it X (0x414FE6) and the pause menu opens its "exit game"
// page with it (0x49F4E6). MapPadActions passes the low 12 bits to the
// actions and maps jump, fire and spin through the button layout chosen by
// 0x52F0CC (0x49EBA0..0x49EBF4; layout 0 keeps them).
namespace gameinput {
inline constexpr uint32_t kSelect = 0x0001, kMenu = 0x0008;
inline constexpr uint32_t kUp = 0x0010, kRight = 0x0020, kDown = 0x0040, kLeft = 0x0080;
inline constexpr uint32_t kCameraLeft = 0x0100, kCameraRight = 0x0200, kVisorToggle = 0x0400, kTargetLock = 0x0800;
inline constexpr uint32_t kCancel = 0x1000, kSpin = 0x2000, kJump = 0x4000, kFire = 0x8000;
inline constexpr uint32_t kDirections = kUp | kRight | kDown | kLeft;
}  // namespace gameinput

// Whether the button word `buttons` has any of the game inputs `inputs`
// (gameinput values, joined with |) held or pressed.
constexpr bool hasInput(uint32_t buttons, uint32_t inputs) { return (buttons & inputs) != 0; }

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
