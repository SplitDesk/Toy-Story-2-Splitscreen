#pragma once
// Level 14's script (0x42E790, which ends at 0x42F30E).

#include <cstdint>

#include "game/addresses/general.hpp"
#include "game/addresses/player.hpp"

namespace ts2::game::addr::level14 {

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The path without jumping, in the code every run runs: the first talk
    // (StartTalk at 0x42EC47, creature 0x26 at 0x52DF68, flag at 0x52DFA8)
    // sets 0x52F2F8 to 1, then 2 once the player's kTalkTimer reads 0 with the
    // HUD timer 0x52AD64 at 0xAA (0x42EC79..0x42EC87). In 2 it ends (0) when
    // 0x830CF0 is 2 (0x42EC97); a jump of kPlayer (0x52F38C 1..4) or his
    // kPlayerSurface 0 sets the timer to 0x63 (0x42ECA7..0x42ECC0); the timer
    // runs down each frame the byte 0x52F1CB is set and below 0x64 it ends
    // (0, 0x4A0E60(2), 0x42ECCA..0x42ECF4).
    {0x26, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The pad puzzle, for a run whose kPlayer is within 0x1F4 of (0xFFF2D540,
// 0xFFFF0609, 0xFFF6728E) (Near at kPuzzleNearCallAt, 0x42E7A6..0x42E7DF):
// its timers 0x52FF70, 0x52FF7C and its intro 0x52FFC8 run by kFrameTicks
// (0x42E826..0x42E946, 0x42E966); while 0x52FF70 is above 0, a landing
// (kPlayerWord64C -0x28, read at kLandedRead) on a pad (kPlayerSurface
// 0x20..0x23) takes one from it and presses that pad (0x42D710,
// 0x42E99F..0x42EA43). kPuzzleEnd is where its paths meet.
inline constexpr Code      kPuzzleNearCall   = {0x0042E7C5, 9, {0xC7, 0x44, 0x24, 0x44, 0x8E, 0x72, 0xF6, 0xFF, 0xE8}};  // mov [esp + 0x44], 0xFFF6728E; call
inline constexpr uintptr_t kPuzzleNearCallAt = 0x0042E7CD;
inline constexpr Code      kPuzzleEnd        = {0x0042EA4A, 5, {0xA1, 0x90, 0xFF, 0x52, 0x00}};  // mov eax, [0x52FF90]
inline constexpr uintptr_t kLandedRead       = 0x0042E9A1;  // operand of cmp [kPlayerWord64C], -0x28

// The sounds every run starts: 0x6F first (kAmbientSoundCallAt), and 0x9C and
// 0x9B at points three quarters of the way from nodes 0 and 0x44 to kCamera
// (0x42EDED..0x42EED1).
inline constexpr Code      kSoundCall[] = {
    {0x0042E799, 4, {0x53, 0x6A, 0x6F, 0xE8}},                 // push ebx; push 0x6F; call
    {0x0042EE57, 6, {0xA3, 0xA0, 0xFF, 0x52, 0x00, 0xE8}},     // mov [0x52FFA0], eax; call
    {0x0042EECC, 6, {0xA3, 0x58, 0xFF, 0x52, 0x00, 0xE8}},     // mov [0x52FF58], eax; call
};
inline constexpr uintptr_t kSoundCallsAt[] = {0x0042E79C, 0x0042EE5C, 0x0042EED1};

// While the byte 0x52F1C8 is set every run makes a particle near kCamera where
// the ground is below it (SpawnParticle kind 0x1B at kDripCallAt,
// 0x42EEE7..0x42EFA6).
inline constexpr Code      kDripCall         = {0x0042EFA0, 2, {0x52, 0xE8}};  // push edx; call
inline constexpr uintptr_t kDripCallAt       = 0x0042EFA1;

// The boss's talk, 0x52FFAC. In 0 the first run whose kPlayer is within 0x12C
// of creature 46 (0x52E448) sets 1 and starts the talk (StartTalk at
// kBossTalkCallAt); in 1 the first run whose kTalkTimer reads 0 (operand
// kBossTalkTimerRead) sets 2 (0x42ED7E..0x42EDB5); from 3 it counts by
// kFrameTicks to 0x78 and goes to the boss (0x4A0DB0, 0x42EDDB). kBossStart
// is on every path before it.
inline constexpr Code      kBossStart        = {0x0042EA97, 6, {0x8B, 0x0D, 0xD4, 0xFF, 0x52, 0x00}};  // mov ecx, [0x52FFD4]
inline constexpr Code      kBossTalkCall     = {0x0042ED62, 11, {0xC7, 0x05, 0xAC, 0xFF, 0x52, 0x00, 0x01, 0x00, 0x00, 0x00, 0xE8}};  // mov [0x52FFAC], 1; call
inline constexpr uintptr_t kBossTalkCallAt   = 0x0042ED6C;
inline constexpr uintptr_t kBossTalkTimerRead = 0x0042ED80;

// On every run, before the pad puzzle.
inline constexpr Code      kScriptStart      = {0x0042E7B5, 8, {0xC7, 0x44, 0x24, 0x3C, 0x40, 0xD5, 0xF2, 0xFF}};  // mov [esp + 0x3C], 0xFFF2D540

}  // namespace ts2::game::addr::level14
