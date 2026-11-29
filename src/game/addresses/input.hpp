#pragma once
// The controls.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

inline constexpr uintptr_t kPadNow           = 0x0088279C;  // uint16 buttons this frame
inline constexpr uintptr_t kPadPrev          = 0x00882794;  // uint16 buttons last frame
inline constexpr uintptr_t kPadActions       = 0x0052AD88;  // uint16 actions this frame
// The actions of the last three frames, shifted by LevelFrame (0x49E0CF).
inline constexpr uintptr_t kPadActionsPrev   = 0x0052F2FE;
inline constexpr uintptr_t kPadActionsOld    = 0x0053C630;
inline constexpr uintptr_t kPadActionsOlder  = 0x0053C632;
inline constexpr uintptr_t kPolledButtons    = 0x00529B00;  // uint16 button word built by PollInput
inline constexpr uintptr_t kJoystickActive   = 0x00529CA0;  // int, PollInput reads the DirectInput joystick when non-zero
inline constexpr uintptr_t kStickX           = 0x00731CD8;  // int -0x8000..0x8000, positive right
inline constexpr uintptr_t kStickY           = 0x00731CDC;  // int -0x8000..0x8000, positive up
// int, set to 1 by PollInput whenever it reads the joystick.
inline constexpr uintptr_t kAnalogMode       = 0x00830C34;

}  // namespace ts2::game::addr
