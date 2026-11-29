#pragma once
// The pause menu.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

// int16, nonzero while the game is paused: the level loop then runs PauseFrame
// instead of LevelFrame (0x49DC6B). LevelFrame sets it on a new press of Start
// (0x49E2C7) with kPauseMenuPage 0 (0x49E2D7), kPauseCameraTimer
// kPauseMenuTicks (0x49E2FD), kPauseCamera from kCamera (0x49E2E9) and
// kMenuOpenSound (0x49E2BE); PauseMenu clears it on closing (Start 0x49FA4F,
// continue 0x49F608, exit level 0x49F90D).
inline constexpr uintptr_t kPaused           = 0x0052B818;
// int16 page of the pause menu: 0 the menu, 1 camera mode, 2 volume control,
// 3 "are you sure?" (no, yes), 4 "continue", "exit game" (Select, 0x49F4E6).
// Exit level (0x49F6B0) and exit game (0x49F9D8) open page 3; its "no" goes
// back to page 0 (0x49F8E5), its "yes" sets kExitState 5 (0x49F929).
inline constexpr uintptr_t kPauseMenuPage    = 0x0052ADB0;
inline constexpr int16_t   kPauseConfirmPage = 3;
inline constexpr int16_t   kPauseExitGamePage = 4;
// int16 the selected line of the page (0x49F542, 0x4A0066).
inline constexpr uintptr_t kPauseMenuItem    = 0x0052B7E4;
// Page 3's "yes" fades the screen to black by writing the fade's state
// itself, not through FadeTo: kFadeTarget 0, kFadeSpeed 6, kWaterDepth -1
// (0x49F942..0x49F95E), with kFadeTimer 0x2E (0x49F939). The last write:
// mov word [0x557A9C], 0xFFFF.
inline constexpr Code      kQuitFade         = {0x0049F95E, 9, {0x66, 0xC7, 0x05, 0x9C, 0x7A, 0x55, 0x00, 0xFF, 0xFF}};
// int, set when exit game opens page 3 (0x49F9E8), cleared by its "no"
// (0x49F8FB); the level loop then leaves the game, not the level (0x49DC9D).
inline constexpr uintptr_t kExitGame         = 0x00830D50;
// int16 the selected line's pulse: PauseFrame adds kFrameTicks, within 0x3F,
// while it is below 100 (0x49E330..0x49E350); opening the menu clears it
// (0x49E2C0).
inline constexpr uintptr_t kMenuPulse        = 0x00529E48;
inline constexpr int16_t   kMenuPulseStop    = 100;
inline constexpr int16_t   kMenuPulseMask    = 0x3F;
// int, counted down by PauseFrame (0x49E3CD); HudBuild draws the pause menu
// only while it is nonzero (0x49FFD7).
inline constexpr uintptr_t kPauseCameraTimer = 0x00830CC8;
inline constexpr int32_t   kPauseMenuTicks   = 0xEC4;
// The game camera when the pause began, put back into kCamera when the pause
// menu closes (0x49FA83).
inline constexpr uintptr_t kPauseCamera      = 0x00830CB0;
// Sounds of the pause menu: opening (0x49E2BE), and choosing or closing
// (0x49FA41).
inline constexpr int       kMenuOpenSound    = 0x3D;
inline constexpr int       kMenuSelectSound  = 0x3E;

}  // namespace ts2::game::addr
