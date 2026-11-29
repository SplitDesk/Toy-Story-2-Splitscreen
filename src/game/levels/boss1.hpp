#pragma once
// Boss 1, the third level played: the game's level 6 (kLevel 6, kLevelOrder
// slot 2; script 0x420060). The boss is creature record 0 (0x52C840).

#include "game/addresses/general.hpp"

namespace ts2::game::addr::boss1 {

// The boss's phase, int 0x52F9A4.
inline constexpr uintptr_t kBossPhase = 0x0052F9A4;

// In 0, the first run whose kPlayer's x is below 0x31F9E sets 1, turns his
// camera to the boss (CameraTo at kBossIntroCallAt, 0x420242..0x420274) and
// sets his kCameraPlace (0x420279..0x4202AB, kBossIntroPlace the last two
// writes). In 1 every run moves the kCameraLookAt and kCameraPlace of the
// player in kPlayer by kFrameTicks (0x4203D5..0x420494), and the first whose
// kCameraTurnTimer is 0 sets 2 (0x420432..0x420441).
inline constexpr Code      kBossIntroCall    = {0x0042026E, 7, {0x89, 0x1D, 0xA4, 0xF9, 0x52, 0x00, 0xE8}};  // mov [kBossPhase], ebx; call
inline constexpr uintptr_t kBossIntroCallAt  = 0x00420274;
inline constexpr Code      kBossIntroPlace   = {0x004202A5, 11, {0x89, 0x15, 0x24, 0xA5, 0x50, 0x00, 0xA3, 0x28, 0xA5, 0x50, 0x00}};

// The run that sees the boss's health (+0x7E) change (0x420085..0x42009F)
// turns the camera of the player in kPlayer to it: at 10 or below for 0x12C
// ticks, sets his kCameraPlace and the phase 3 (CameraTo at
// kBossDeathCallAt, 0x4200B4..0x42011E, kBossDeathPlace the phase's write),
// above 10 for 0x78 ticks (CameraTo at kBossHitCallAt, 0x420131..0x420144).
inline constexpr Code      kBossDeathCall    = {0x004200D4, 11, {0xC7, 0x05, 0x90, 0xF9, 0x52, 0x00, 0x2C, 0x01, 0x00, 0x00, 0xE8}};  // mov [0x52F990], 0x12C; call
inline constexpr uintptr_t kBossDeathCallAt  = 0x004200DE;
inline constexpr Code      kBossDeathPlace   = {0x0042011E, 10, {0xC7, 0x05, 0xA4, 0xF9, 0x52, 0x00, 0x03, 0x00, 0x00, 0x00}};
inline constexpr Code      kBossHitCall      = {0x0042013A, 11, {0xC7, 0x05, 0x90, 0xF9, 0x52, 0x00, 0x78, 0x00, 0x00, 0x00, 0xE8}};  // mov [0x52F990], 0x78; call
inline constexpr uintptr_t kBossHitCallAt    = 0x00420144;

// In 2 the boss runs at its target 0x52C89C, 0x52C8A4 (record +0x5C, +0x64),
// which every run sets to kPlayer's x and z (kBossTargetX, kBossTargetZ:
// mov eax, [kPlayer x or z], 0x420587..0x420596). While the byte 0x52F1CB is
// set and 0x52F990 is 0, a run whose kPlayer is near the boss (Near, range
// 0x190, the call at kBossShotNearCallAt) fires a shot (0x40FAE0 at
// 0x420548).
inline constexpr Code      kBossTargetX      = {0x00420587, 5, {0xA1, 0x00, 0xF3, 0x52, 0x00}};
inline constexpr Code      kBossTargetZ      = {0x00420591, 5, {0xA1, 0x08, 0xF3, 0x52, 0x00}};
inline constexpr Code      kBossShotNearCall = {0x00420501, 11, {0x68, 0x40, 0xC8, 0x52, 0x00, 0x68, 0x00, 0xF3, 0x52, 0x00, 0xE8}};
inline constexpr uintptr_t kBossShotNearCallAt = 0x0042050B;

// In 3 every run moves the kCameraLookAt y of the player in kPlayer by
// kFrameTicks (0x4207A8..0x4207BB), raises event 1 on the boss while his
// kCameraTurnTimer is below 0x78 (CreatureEvent at kBossBurstCallAt,
// 0x4207C3..0x4207CE), and the first whose timer is 0 sets his kEventState to
// 1 (kBossDeathEnd), the game's level end (PlayerStep4A0F80, 0x4A1806), and
// the phase to 4.
inline constexpr Code      kBossBurstCall    = {0x004207C8, 7, {0x53, 0x68, 0x40, 0xC8, 0x52, 0x00, 0xE8}};  // push ebx; push boss; call
inline constexpr uintptr_t kBossBurstCallAt  = 0x004207CE;
inline constexpr Code      kBossDeathEnd     = {0x004207E9, 6, {0x89, 0x1D, 0xC4, 0x0C, 0x83, 0x00}};  // mov [kEventState], ebx

// Where every run has passed the phases (mov bl, [0x52C880]; 0x420835).
inline constexpr Code      kBossPhasesDone   = {0x00420835, 6, {0x8A, 0x1D, 0x80, 0xC8, 0x52, 0x00}};

// Sounds every run of the script starts (StartSound): 0x66 at kCameraLookAt
// while 0x52F990 is below 0x5A (0x4201DE), 0x61 at the boss in phases 1 and 2
// while 0x52F990 is 0 (0x4202CF), 0x65 at the boss's target while 0x52F9A0 is
// below 0x226 (0x42059D).
inline constexpr Code      kBossSoundCall[] = {
    {0x004201DE, 8, {0x68, 0x00, 0xA5, 0x50, 0x00, 0x6A, 0x66, 0xE8}},
    {0x004202CF, 8, {0x68, 0x40, 0xC8, 0x52, 0x00, 0x6A, 0x61, 0xE8}},
    {0x0042059D, 8, {0x68, 0x9C, 0xC8, 0x52, 0x00, 0x6A, 0x65, 0xE8}},
};
inline constexpr uintptr_t kBossSoundCalls[] = {0x004201E5, 0x004202D6, 0x004205A4};

}  // namespace ts2::game::addr::boss1
