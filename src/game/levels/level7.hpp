#pragma once
// Level 7's script (0x421340).

#include <cstddef>

#include "game/addresses/general.hpp"

namespace ts2::game::addr::level7 {

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The hen's egg, in the code every run runs: its talk (StartTalk at
    // 0x422383 or 0x4223A5, creature 0xD at 0x52D02C, flag 0x52D06C) sets
    // 0x52F2F8 to 1 with the timer 0x52AD64 at 0x96 (0x7E the second time),
    // then 2 once the player's kTalkTimer reads 0 (0x4223D1..0x4223E8). In 2
    // each run takes one from the timer while the byte 0x52F1CB is set
    // (0x422458..0x422462); below 0x64 it goes back to 0 (0x422473..0x422487);
    // once creature 6's type (0x52CBFC) is 0 the egg is reached (0x42240F..
    // 0x422430).
    {0x0D, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The chick in the egg, creature 6 (0x52CBE8): every run sets bits
// kChickShown of its kCreatureFlags (kCreatureInView and 0x80, touchable)
// while 0x52F2F8 is not 0 and 0x52FA24 is 0 (0x4224A2..0x4224AE) and clears
// them otherwise (kChickHide, 0x4224CB).
inline constexpr size_t    kEggEvent         = 0;  // in kOwnedEvents
inline constexpr uintptr_t kChickFlags       = 0x0052CC28;  // byte
inline constexpr uint8_t   kChickShown       = 0x81;
inline constexpr uintptr_t kDoorTimer        = 0x0052FA24;
inline constexpr Code      kChickHide        = {0x004224CB, 7, {0x80, 0x25, 0x28, 0xCC, 0x52, 0x00, 0x7E}};  // and [kChickFlags], 0x7E

// Sounds every run of the script starts (StartSound): 0x75 at the door's node
// 0x21 while it moves (0x421497), 0x7A at each lift while it rises (0x421AFE,
// 0x421CD0, after setting the pitch 0x830E3C).
inline constexpr Code      kSoundCall[] = {
    {0x00421497, 3, {0x6A, 0x75, 0xE8}},
    {0x00421AFE, 8, {0x66, 0x89, 0x0D, 0x3C, 0x0E, 0x83, 0x00, 0xE8}},
    {0x00421CD0, 7, {0x66, 0xA3, 0x3C, 0x0E, 0x83, 0x00, 0xE8}},
};
inline constexpr uintptr_t kSoundCalls[] = {0x00421499, 0x00421B05, 0x00421CD6};

// Two dispensers: while the byte 0x52F1CB is set (once every 0x40 ticks), a
// run whose kPlayer is in a box (0x49F460 with kPlayer, x and z bounds) makes
// one particle: the gumball machine (0x421FE9..0x42206B, kind 0x19, sound
// 0x74) and the second (0x422073..0x42210D, kind 0x18).
inline constexpr Code      kDispenserBoxCall[] = {
    {0x0042200A, 6, {0x68, 0x00, 0xF3, 0x52, 0x00, 0xE8}},  // push kPlayer; call
    {0x00422094, 6, {0x68, 0x00, 0xF3, 0x52, 0x00, 0xE8}},
};
inline constexpr uintptr_t kDispenserBoxCalls[] = {0x0042200F, 0x00422099};

// The spring on kPlayerSurface 8 (0x42186E..0x42195A, entered at
// kSpringStart, left at kSpringEnd, where every path meets): with
// 0x52F38E and kPlayerWord64C not 0 and the count kSpringCount 0, the player
// in kPlayer on it starts the count at 2 (0x421885..0x4218A6); while above 0
// it grows by kFrameTicks (read at kSpringTicksReads) and as it passes 6 the
// player in kPlayer is thrown up (0x434090 at 0x4218F6); past 0x20 it goes to
// -0x20 and back up to 0 by kFrameTicks.
inline constexpr Code      kSpringStart      = {0x0042186E, 7, {0x66, 0x39, 0x3D, 0x8E, 0xF3, 0x52, 0x00}};  // cmp [0x52F38E], di
inline constexpr Code      kSpringEnd        = {0x00421960, 7, {0x66, 0x39, 0x3D, 0x8E, 0xF3, 0x52, 0x00}};  // cmp [0x52F38E], di
inline constexpr uintptr_t kSpringCount      = 0x0052F9C0;
// The operands of mov ecx, [kFrameTicks] and add eax, [kFrameTicks].
inline constexpr uintptr_t kSpringTicksReads[] = {0x004218BF, 0x0042194D};

// The spring on object 0: while 0x52FA24 is above 0, every run whose
// object 0 has kObjectStoodOn (ObjectFlags at kStandTestCallAt) throws the
// player in kPlayer up (0x4214D9..0x421572).
inline constexpr Code      kStandTestCall    = {0x004214D9, 2, {0x57, 0xE8}};  // push edi (0); call ObjectFlags
inline constexpr uintptr_t kStandTestCallAt  = 0x004214DA;

// The two lifts, objects 0xA and 0xE: stood on and pushed down they start,
// rise by kFrameTicks and, past their top (0x421BDB, 0x421D4B), throw up the
// player in kPlayer if the object is stood on and not touched (ObjectFlags at
// 0x421BFB, 0x421D6D): the throw runs from kLiftThrow to kLiftThrowEnd (its
// last write), once, in the run that sees the top.
struct LiftThrow {
    int object;
    Code start;  // push 2; push -0xA00
    Code end;    // mov [0x52F348], bx
};
inline constexpr LiftThrow kLiftThrows[] = {
    {0xA, {0x00421C0A, 7, {0x6A, 0x02, 0x68, 0x00, 0xF6, 0xFF, 0xFF}}, {0x00421C52, 7, {0x66, 0x89, 0x1D, 0x48, 0xF3, 0x52, 0x00}}},
    {0xE, {0x00421D7C, 7, {0x6A, 0x02, 0x68, 0x00, 0xF6, 0xFF, 0xFF}}, {0x00421DC5, 7, {0x66, 0x89, 0x1D, 0x48, 0xF3, 0x52, 0x00}}},
};

// The locks, creatures 7, 8 and 9 (defs at 0x52CD1C, 0x52CDB8, 0x52CE54):
// every run gives their defs the flags 4, which a bolt particle passes through
// (0x411C6A), when the kShotsLeft of the player in kPlayer is kShotsFull, and
// 5 otherwise (0x421F39..0x421F79). At kLockShots the shots are in eax.
inline constexpr Code      kLockShots        = {0x00421F39, 5, {0xA1, 0x68, 0x29, 0x88, 0x00}};  // mov eax, [kShotsLeft]

// The dinosaur boss (creature 0, type 26, update 0x420AF0) and its phase,
// int 0x52FA14. In 0 the first run with 0x52F38E not 0, kPlayer's y above
// -0x63C and kCameraArea 4 sets 1 and starts the boss's talk (StartTalk at
// kBossTalkCallAt, 0x42253D..0x42256D); in 1 the first run whose kTalkTimer
// reads 0 (0x42257E, operand kBossTalkTimerRead) sets 2 and the fight starts
// (0x422586..0x4225B0); from 3 it counts to 0x78 by kFrameTicks and ends the
// level (0x4A0DB0(4, 0) at 0x4225DA). kBossStart is on every path into the
// phase's code (0x422524..0x42257E).
inline constexpr Code      kBossStart        = {0x00422524, 5, {0xA1, 0x14, 0xFA, 0x52, 0x00}};  // mov eax, [0x52FA14]
inline constexpr Code      kBossTalkCall     = {0x00422567, 7, {0x89, 0x1D, 0x14, 0xFA, 0x52, 0x00, 0xE8}};  // mov [0x52FA14], ebx; call
inline constexpr uintptr_t kBossTalkCallAt   = 0x0042256D;
inline constexpr uintptr_t kBossTalkTimerRead = 0x00422580;

// The dinosaur (creature callback kBossUpdate, set at 0x406EF7; phase
// 0x52FA14) fires (0x420B4F), runs a part of its fight (0x420D63..0x420D73)
// and shows its bar (0x420EA4) only while kCameraArea is kBossArea.
inline constexpr uintptr_t kBossUpdate       = 0x00420AF0;
inline constexpr int32_t   kBossArea         = 4;

}  // namespace ts2::game::addr::level7
