#pragma once
// Gamepads through SDL3's gamepad subsystem, without an SDL window, read on
// a thread of SDL's own. Pads are numbered from 0 up to kMaxPads: a pad keeps
// its number while it is connected, and a pad that connects takes the lowest
// free number, so one plugged in again takes back the number it had when no
// other pad has taken it.

#include <cstdint>

#include "core/pad_layout.hpp"

namespace ts2::gamepads {

inline constexpr int kMaxPads = 16;

// Loads SDL3 and starts its thread. Runs on the game's thread, not in
// DllMain.
bool init();
void shutdown();

// Takes the latest state of the pads, which connected(), read() and
// leftStick() return until the next update(); runs once per game frame.
void update();

// Returns whether a pad is connected as number `index`.
bool connected(int index);

// Reads the inputs held on pad `index`; returns false when no pad is
// connected there.
bool read(int index, PadInputs& held);

// Reads the left stick of pad `index`, each axis -1..1 with y positive down;
// returns false when no pad is connected there.
bool leftStick(int index, float& x, float& y);

}  // namespace ts2::gamepads
