#pragma once
// Boss 4, the twelfth level played: the game's level 12 (kLevel 12; script
// 0x42B3A0, which ends at 0x42BE57). The boss is creature record 0
// (0x52C840).

#include <cstdint>

#include "game/addresses/general.hpp"

namespace ts2::game::addr::boss4 {

// The boss's phase, int 0x52FE24.
inline constexpr uintptr_t kBossPhase = 0x0052FE24;

// In 0 the first run whose kPlayer's x is above 0xFFFE74D5 sets 1, restarts
// the music (0x47D880), turns his camera to the boss (CameraTo at
// kBossIntroCallAt) and sets his kCameraLookAt y and kCameraPlace by the
// boss, with sound 0xD8 (0x42B5CE..0x42B62F); kBossIntroSet follows. In 1
// every run moves the boss up and the kCameraPlace of the player in kPlayer
// by kFrameTicks while his kCameraTurnTimer is not 0 (0x42B69F..0x42B719),
// and the first whose timer is 0 sets 2 (0x42B720..0x42B73D). kBossPhaseTest
// (cmp [kBossPhase], 2) is on every path after them.
inline constexpr Code      kBossIntroCall    = {0x0042B5E7, 7, {0x89, 0x35, 0x24, 0xFE, 0x52, 0x00, 0xE8}};  // mov [kBossPhase], esi; call
inline constexpr uintptr_t kBossIntroCallAt  = 0x0042B5ED;
inline constexpr Code      kBossIntroSet     = {0x0042B634, 6, {0x8B, 0x0D, 0xD4, 0xF2, 0x52, 0x00}};  // mov ecx, [kFrameTicks]
inline constexpr Code      kBossPhaseTest    = {0x0042B746, 6, {0x39, 0x3D, 0x24, 0xFE, 0x52, 0x00}};  // cmp [kBossPhase], edi

// In 2 the run that sees the boss's health (+0x7E) change from 0x52FE00
// makes him unhurtable for 0x3C ticks (def flags 4, 0x52FE04); below 10 it
// sets 3, turns the camera of the player in kPlayer to the boss (CameraTo at
// kBossDeathCallAt), sets his kCameraLookAt and kCameraPlace and the level's
// token bit (0x42B829..0x42B900). The boss's shots and moves follow the
// timer 0x52FE30 by kFrameTicks (0x42B95D..0x42BB34): at 0x92, 0x8A and 0x7E
// it fires from its hand (0x43C1C0) one shot (ParticleAdd at
// kBossShotCallAt): kind 0x6C straight along its yaw, or, while 0x52FE34 is
// set or its health is below 0x14 at 0x8A, kind 0x6D, which homes on kPlayer
// (flags 8, +0x10 -1: ParticlesUpdate 0x410FC3..0x410FFA).
inline constexpr Code      kBossDeathCall    = {0x0042B84F, 11, {0xC7, 0x05, 0x24, 0xFE, 0x52, 0x00, 0x03, 0x00, 0x00, 0x00, 0xE8}};  // mov [kBossPhase], 3; call
inline constexpr uintptr_t kBossDeathCallAt  = 0x0042B859;
inline constexpr Code      kBossShotCall     = {0x0042BAE9, 2, {0x50, 0xE8}};  // push eax; call
inline constexpr uintptr_t kBossShotCallAt   = 0x0042BAEA;

// In 3 the boss spins and rises by kFrameTicks; every run above 0x11170
// starts sound 0x9E (kRiseSoundCallAt) and, while the kCameraTurnTimer of the
// player in kPlayer is above 0x32, makes a particle (ParticleAdd kind 0x70 at
// kRiseParticleCallAt); every run sets his kCameraLookAt and kCameraPlace by
// the boss (0x42BB72..0x42BD7C). The first run whose timer is 0 sets his
// kEventState to 1 (kBossDeathEnd), the game's level end, and 4.
inline constexpr Code      kRiseSoundCall    = {0x0042BC49, 8, {0x6A, 0x01, 0x68, 0x9E, 0x00, 0x00, 0x00, 0xE8}};  // push 1; push 0x9E; call
inline constexpr uintptr_t kRiseSoundCallAt  = 0x0042BC50;
inline constexpr Code      kRiseParticleCall = {0x0042BCB7, 2, {0x51, 0xE8}};  // push ecx; call
inline constexpr uintptr_t kRiseParticleCallAt = 0x0042BCB8;
inline constexpr Code      kBossDeathEnd     = {0x0042BD8A, 10, {0xC7, 0x05, 0xC4, 0x0C, 0x83, 0x00, 0x01, 0x00, 0x00, 0x00}};  // mov [kEventState], 1

// The sound every run of the script starts first (StartSound 0x67).
inline constexpr Code      kAmbientSoundCall   = {0x0042B3A9, 4, {0x55, 0x6A, 0x67, 0xE8}};  // push ebp; push 0x67; call
inline constexpr uintptr_t kAmbientSoundCallAt = 0x0042B3AC;

}  // namespace ts2::game::addr::boss4
