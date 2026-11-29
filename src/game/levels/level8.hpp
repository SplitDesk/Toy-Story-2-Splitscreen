#pragma once
// Level 8's script (0x423200).

#include <cstdint>

#include "game/addresses/general.hpp"
#include "game/addresses/player.hpp"

namespace ts2::game::addr::level8 {

// Its area sections test kPlayerArea: area 4 at 0x4235C9 (esi = 4, 0x4235CE),
// area 2 at 0x423FF2, area 5 at 0x424279 (the boss's talk, in the code every
// run runs).
inline constexpr AreaSection kAreaSections[] = {
    // The claw machine: its button (kPlayerSurface 8, 0x42369E), its moves
    // and its drop advance by kFrameTicks.
    {4, {0x004235DB, 6, {0x39, 0x3D, 0x18, 0xFB, 0x52, 0x00}}, {0x00423F29, 5, {0x68, 0x8A, 0x9D, 0x04, 0x00}}, false, kPlayerArea},
    // The cannon: see kCannonStep.
    {2, {0x00423FFF, 10, {0x81, 0x3D, 0x00, 0xF3, 0x52, 0x00, 0x67, 0xB4, 0x01, 0x00}}, {0x004241B1, 5, {0x8D, 0x4C, 0x24, 0x18, 0x51}}, false, kPlayerArea},
};

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The zipline race, in the code every run runs: its talk (StartTalk at
    // 0x42331E, creature 1 at 0x52C8DC) sets 0x52F2F8 to 1, then 2 once the
    // player's kTalkTimer reads 0 (0x42334C..0x423362). In 2, with 0x52F39C
    // not 0, a kPlayer whose y is not below -0x1419A loses (4, 0x423378); one
    // in the end box wins (3, token 0x4A0DB0(2, 0) at 0x4233B8) and one out of
    // the course box loses (4, 0x4233E7); the racer reaching the end first
    // also sets 4 (0x42348A..0x423499).
    {1, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The lightning box: every run whose kPlayer is in the box (0x49F460 at
// kLightningBoxCallAt) calls 0x422D20 for its two strikes (0x4235B9..
// 0x4235C1), whose timers 0x52FB90 run by kFrameTicks (read at
// kLightningTicksRead) and strike near kPlayer (0x422DDF..0x422E4D).
inline constexpr Code      kLightningBoxCall = {0x004235A6, 8, {0x68, 0x00, 0xF3, 0x52, 0x00, 0x33, 0xFF, 0xE8}};  // push kPlayer; xor edi, edi; call
inline constexpr uintptr_t kLightningBoxCallAt = 0x004235AD;
inline constexpr uintptr_t kLightningTicksRead = 0x00422D24;  // operand of mov eax, [kFrameTicks]

// The claw machine's motor sound (StartSound 0x82 at 0x52FAE8), every frame
// it moves (0x4237F1..0x423805).
inline constexpr Code      kClawSoundCall    = {0x004237FE, 8, {0x66, 0x89, 0x0D, 0x3C, 0x0E, 0x83, 0x00, 0xE8}};  // mov [0x830E3C], cx; call
inline constexpr uintptr_t kClawSoundCallAt  = 0x00423805;

// The cannon (area 2, with kPlayer's x below 0x1B467): its timer 0x52FB98
// grows by kFrameTicks; past 0xC8, each frame the byte 0x52F1C9 is set
// (read at kCannonStep) it steps along its path 0x52FAF8 (0x424039..
// 0x424081) and fires at kPlayer when he is near the new point (0x49F400,
// range 0x300, at kCannonNearCallAt; ParticleAdd at 0x42419B, sound 0xD at
// 0x4241A7); kCannonFired is after both.
inline constexpr Code      kCannonStep       = {0x0042402C, 5, {0xA0, 0xC9, 0xF1, 0x52, 0x00}};  // mov al, [0x52F1C9]
inline constexpr Code      kCannonNearCall   = {0x00424090, 7, {0x68, 0x00, 0xF3, 0x52, 0x00, 0x50, 0xE8}};  // push kPlayer; push eax; call
inline constexpr uintptr_t kCannonNearCallAt = 0x00424096;
inline constexpr Code      kCannonFired      = {0x004241AC, 5, {0x83, 0xC4, 0x38, 0x33, 0xFF}};  // add esp, 0x38; xor edi, edi
inline constexpr int32_t   kCannonArea       = 2;
inline constexpr int32_t   kCannonMaxX       = 0x1B467;

// The boss (update 0x422660) and its phase, int 0x52FAE0. In 0 the first run
// with 0x52F38E not 0, kPlayerArea 5 and kPlayer's y above -0x27A80 sets 1
// and starts the boss's talk (StartTalk at kBossTalkCallAt, 0x42426C..
// 0x4242AE); in 1 the first run whose kTalkTimer reads 0 (0x4242C0, operand
// kBossTalkTimerRead) sets 2 and the fight starts (0x4242CC..0x42430E); from
// 3 it counts to 0x78 by kFrameTicks and ends the level (0x4A0DB0(4, 0) at
// 0x424344). kBossStart is on every path into the phase's code (0x424263..
// 0x4242C0).
inline constexpr Code      kBossStart        = {0x00424263, 5, {0xA1, 0xE0, 0xFA, 0x52, 0x00}};  // mov eax, [0x52FAE0]
inline constexpr Code      kBossTalkCall     = {0x004242A4, 11, {0xC7, 0x05, 0xE0, 0xFA, 0x52, 0x00, 0x01, 0x00, 0x00, 0x00, 0xE8}};  // mov [0x52FAE0], 1; call
inline constexpr uintptr_t kBossTalkCallAt   = 0x004242AE;
inline constexpr uintptr_t kBossTalkTimerRead = 0x004242C2;

// The boss's update (creature callback kBossUpdate, set at 0x406FCC): while
// kPlayerArea is not kBossArea it goes back to its home (+0x5C..+0x64 from
// +0x50..+0x58, 0x422690..0x4226A8); its bar too needs it (0x4228AD).
inline constexpr uintptr_t kBossUpdate       = 0x00422660;
inline constexpr int32_t   kBossArea         = 5;

}  // namespace ts2::game::addr::level8
