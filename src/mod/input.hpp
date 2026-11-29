#pragma once
// The players' controls. Every device is treated the same: each SDL gamepad
// and the keyboard is one device, read into the game's controller state.
//
// While the title screen shows nobody has joined and every device reaches the
// game; the device whose Cross (jump) skips the title screen joins as player
// 1. After that a press of Cross or Start on a device nobody uses joins the
// next player. A player whose pad is disconnected keeps his slot until a pad
// is connected or an unused device presses Cross or Start, which takes it
// over. Leaving the main menu for the title screen empties the slots.
//
// Player 1's state is what the game reads. The keyboard's state is the one
// the game's own key bindings give.

#include <cstdint>

#include "common/config.hpp"
#include "core/pad_mapping.hpp"

namespace ts2::input {

// Hooks the game's input poll and its main menu.
bool install(const Config& cfg);

// Returns the number of players who joined.
int players();

// Returns the controller state of the player in `slot`, as of the last poll;
// nothing held when the slot is empty.
PadState state(int slot);

// Returns the buttons (gamebits) held by the player in `slot`.
uint16_t buttons(int slot);

// Removes the player in `slot`; the players after him move up one slot.
void leave(int slot);

}  // namespace ts2::input
