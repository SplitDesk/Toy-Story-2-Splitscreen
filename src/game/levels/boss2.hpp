#pragma once
// Boss 2, the sixth level played: the game's level 3 (kLevel 3, kLevelOrder
// slot 5; script 0x41AA10). The boss is creature record 0 (0x52C840).

#include "game/addresses/general.hpp"

namespace ts2::game::addr::boss2 {

// The boss's phase, int 0x52F754. In 0, the first run whose kPlayer is near
// the boss (0x49F3C0, range 0x17C) sets 1 and turns his camera to it
// (CameraTo at kBossIntroCallAt, 0x41AABE..0x41AAF9); in 1 the first run whose
// kCameraTurnTimer is 0 sets 999 (0x41ABA5..0x41ABBA). In 999 it fights; each
// hit turns the camera of the player in kPlayer to it (CameraTo at
// kBossHitCallAt, 0x41ADFE..0x41AE3E).
inline constexpr Code      kBossIntroCall         = {0x0041AAF3, 7, {0x89, 0x0D, 0x44, 0xC8, 0x52, 0x00, 0xE8}};  // mov [0x52C844], ecx; call
inline constexpr uintptr_t kBossIntroCallAt       = 0x0041AAF9;
inline constexpr Code      kBossHitCall           = {0x0041AE37, 8, {0x66, 0x89, 0x2D, 0xB8, 0xC8, 0x52, 0x00, 0xE8}};  // mov [0x52C8B8], bp; call
inline constexpr uintptr_t kBossHitCallAt         = 0x0041AE3E;

// The run that sees the boss's damage (0x52F6F0) reach 0x3800 sets 1000
// (0x41AD23..0x41ADF9) and turns the camera of the player in kPlayer to it:
// CameraTo with the boss, 0x1A4 and 0x10, kPlayer moved by kBossCameraShift
// along x and z for the call (0x41AD56..0x41ADE2).
inline constexpr Code      kBossDeathCameraCall   = {0x0041ADA4, 6, {0xA3, 0x08, 0xF3, 0x52, 0x00, 0xE8}};  // mov [0x52F308], eax; call
inline constexpr uintptr_t kBossDeathCameraCallAt = 0x0041ADA9;
inline constexpr int32_t   kBossCameraShift       = 0x2710;

// In 1000 every run sets the kCameraLookAt of the player in kPlayer to the
// boss (0x41AFDD..0x41B00A), and the first whose kCameraTurnTimer is below
// 0xB4 sets 1001 (0x41AFF8..0x41B029). In 1001 the first whose
// kCameraTurnTimer is 0 sets 1002 (0x41B1AD..0x41B1C2). From 1002 it grows by
// kFrameTicks while the kEventState of the player in kPlayer is 0, and past
// 0x406 sets that kEventState to 1 (0x41B1CC..0x41B1ED): the game's level end
// (PlayerStep4A0F80, 0x4A1806).
inline constexpr Code      kBossDeathEnd          = {0x0041B1ED, 6, {0x89, 0x1D, 0xC4, 0x0C, 0x83, 0x00}};  // mov [kEventState], ebx

// From 1001 every run (0x41B067..0x41B0FD) adds kFrameTicks x 0x60 to the
// speed 0x52F6FC, moves the y of the boss's node 0 (0x52F6F4, 0x41B0D8..
// 0x41B0F5) by it, bounces it off ecx (the boss's y less 0x7D0, 0x41B099..
// 0x41B0D5), and raises the kCameraLookAt y of the player in kPlayer by
// kBossTargetRise (0x41B093). At kBossFall the speed is in eax, the look-at
// y in ebx and the floor in ecx.
inline constexpr Code      kBossFall              = {0x0041B08B, 6, {0x8B, 0x15, 0xF4, 0xF6, 0x52, 0x00}};  // mov edx, [0x52F6F4]
inline constexpr uint32_t  kBossTargetRise        = 0x80;

// The boss's throw: in the run that sees the boss's request, the int16 at
// record +0x8A (0x52C8CA) set to 1 by its creature script (CreatureUpdate's
// opcode at 0x4079D9), the script makes a particle of kind 0x3F at the boss
// (ParticleAdd at kBossThrowCallAt, 0x41AF5C..0x41AF92) and clears the request
// (0x41AFBF). Kind 0x3F's flags (template 0x4EC160 + 0x3F x 16, +0xA: 0x1AA)
// have bit 8, and its +0x10 is -1 (the fifth argument -2 halved, 0x40FBF3..
// 0x40FC03): ParticlesUpdate turns it towards kPlayer (0x410F7F..0x410FE7).
inline constexpr Code      kBossThrowCall         = {0x0041AF8F, 4, {0x52, 0x50, 0x51, 0xE8}};  // push edx; push eax; push ecx; call
inline constexpr uintptr_t kBossThrowCallAt       = 0x0041AF92;

// The boss's creature update (kBossUpdate, set at 0x406EAD and called by
// CreatureUpdate at 0x4085CC): it gives the boss's def the flags 4, which a
// bolt particle passes through (0x411C6A), when the kShotsLeft of the player
// in kPlayer is kShotsFull, and 5 otherwise while 0x52F804 is above 0
// (0x41B883..0x41B8C4). kBossShotsRead is the operand of that cmp. It is
// also level4::kBossUpdate: 0x52F804 is level 4's boss phase (0x41B9C6).
inline constexpr Code      kBossUpdate            = {0x0041B780, 7, {0x83, 0xEC, 0x10, 0x8B, 0x44, 0x24, 0x14}};  // sub esp, 0x10; mov eax, [esp+0x14]
inline constexpr uintptr_t kBossShotsRead         = 0x0041B885;

}  // namespace ts2::game::addr::boss2
