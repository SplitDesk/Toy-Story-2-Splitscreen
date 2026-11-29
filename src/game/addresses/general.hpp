#pragma once
// The exe's code, the current level and frame, and the shape of a level's
// script that the level files describe (game/levels).

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

// The exe's code.
inline constexpr uintptr_t kCodeBegin        = 0x00401000;
inline constexpr uintptr_t kCodeEnd          = 0x004DBD4B;

// int16 renderer in use: kRenderModeD3D or 1 for the native software renderer.
inline constexpr uintptr_t kRenderMode       = 0x00534554;
inline constexpr int16_t   kRenderModeD3D    = 2;
inline constexpr uintptr_t kSoftwareRender   = 0x00884484;  // int, non-zero while the software renderer draws
// int current level: the game's number for it, kLevelOrder's entry for the
// level slot int16 kLevelSlot (0x4986F3..0x498701, 0x49DB58..0x49DB66).
// kLevelOrder is 1, 2, 6, 4, 5, 3, 7, 8, ... 15, so the third level played
// is the game's level 6 (boss 1) and the sixth its level 3 (boss 2).
inline constexpr uintptr_t kLevel            = 0x0088278C;
inline constexpr uintptr_t kLevelSlot        = 0x0052AD8A;
inline constexpr uintptr_t kLevelOrder       = 0x0050268C;  // int[]
inline constexpr uintptr_t kFrameTicks       = 0x0052F2D4;  // int ticks (1/60 s) in this frame, set by the frame limiter

// int area the camera of the view drawn last is in, set by RenderFrame
// (0x440FE8, 0x44107C, 0x44116A). The level scripts run a section per area.
inline constexpr uintptr_t kCameraArea       = 0x0054DEA0;
// A camera area no section tests for.
inline constexpr int32_t   kNoArea           = -1;

// LevelFrame's call of LevelScript: `push ecx; call`, the call at
// kLevelScriptCallAt.
inline constexpr Code      kLevelScriptCall  = {0x0049E180, 2, {0x51, 0xE8}};
inline constexpr uintptr_t kLevelScriptCallAt = 0x0049E181;

// A level script's section for one area: from the first instruction after
// its test of `variable` (kCameraArea, or kPlayerArea) to the instruction
// that test jumps to when it fails. endLoadsTicks, startLoadsTicks: the end
// or start instruction loads kFrameTicks into ecx.
struct AreaSection {
    int area;
    Code start;
    Code end;
    bool endLoadsTicks;
    uintptr_t variable = kCameraArea;
    bool startLoadsTicks = false;
};

// A level event that belongs to the player who starts it by talking to its
// creature (StartTalk's first argument). While `active` holds a value from
// `activeFirst` to `activeLast`, it is advanced and cancelled from his script
// run only: when its code is the script's section of `area`, that section
// runs only for him and its cancel test, `mov eax, [kCameraArea]` at
// `cancelTest`, reads `area` for the other players; when its code runs in
// every run (`area` kNoArea), the other players' runs read `active` as 0.
// HudBuild sees it active only for him, and the creature collides with him
// only: his touch hits it (PlayerCollideCreatures, CreatureHit at 0x4076BB;
// the race car slows down) and it knocks him back (PlayerHurt at 0x4076C8).
struct OwnedEvent {
    int creature;
    uintptr_t active;
    int32_t activeFirst, activeLast;
    int32_t area;
    Code cancelTest;  // `at` 0 when the event has none
};

}  // namespace ts2::game::addr
