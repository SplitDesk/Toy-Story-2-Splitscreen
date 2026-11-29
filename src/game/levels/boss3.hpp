#pragma once
// Boss 3, the ninth level played: the game's level 9 (kLevel 9, kLevelOrder
// slot 8; script 0x424490). The boss is creature record 0 (0x52C840).

#include <cstdint>

#include "game/addresses/general.hpp"

namespace ts2::game::addr::boss3 {

// The boss's phase, int 0x52FC04.
inline constexpr uintptr_t kBossPhase = 0x0052FC04;

// In 0, the first run whose kPlayer's z is above -0x1BB58 sets 1, restarts
// the music (0x47D880), turns his camera to the boss (CameraTo at
// kBossIntroCallAt), puts his kCameraPlace above him and sets his camera path
// from it (CameraPath at kBossIntroPathCallAt; 0x424AE7..0x424B5B). In 1
// every run moves the kCameraPlace of the player in kPlayer up by kFrameTicks
// and his kCameraLookAt to the boss (0x424BA1..0x424BE6, kBossIntroMoved
// after), and the first whose kCameraTurnTimer is 0 sets 2 (0x424C0E..
// 0x424C1B).
inline constexpr Code      kBossIntroCall       = {0x00424B1A, 11, {0xC7, 0x05, 0xCC, 0xFB, 0x52, 0x00, 0x00, 0x80, 0xFC, 0xFF, 0xE8}};  // mov [0x52FBCC], -0x38000; call
inline constexpr uintptr_t kBossIntroCallAt     = 0x00424B24;
inline constexpr Code      kBossIntroPathCall   = {0x00424B55, 7, {0x89, 0x15, 0x28, 0xA5, 0x50, 0x00, 0xE8}};  // mov [kCameraPlace + 8], edx; call
inline constexpr uintptr_t kBossIntroPathCallAt = 0x00424B5B;
inline constexpr Code      kBossIntroMoved      = {0x00424C0E, 6, {0x39, 0x35, 0xF4, 0xA1, 0x50, 0x00}};  // cmp [kCameraTurnTimer], esi

// The run that sees the boss's health (+0x7E) change while the phase is
// below 4 (0x424850..0x42488E): in 2 it turns the camera of the player in
// kPlayer to the boss for 0x168 ticks (CameraTo at kBossHitCallAt); at 10 or
// below for 0xF0 (CameraTo at kBossDeathCallAt), sets his kCameraPlace by his
// yaw, the level's token bit and phase 4, and sets his camera path (CameraPath
// at kBossDeathPathCallAt; 0x424944..0x4249F5).
inline constexpr Code      kBossHitCall         = {0x00424926, 11, {0xC7, 0x05, 0xC0, 0xFB, 0x52, 0x00, 0x58, 0x02, 0x00, 0x00, 0xE8}};  // mov [0x52FBC0], 0x258; call
inline constexpr uintptr_t kBossHitCallAt       = 0x00424930;
inline constexpr Code      kBossDeathCall       = {0x00424959, 6, {0x68, 0x40, 0xC8, 0x52, 0x00, 0xE8}};  // push boss; call
inline constexpr uintptr_t kBossDeathCallAt     = 0x0042495E;
inline constexpr Code      kBossDeathPathCall   = {0x004249EE, 8, {0xC6, 0x80, 0xD7, 0xF0, 0x52, 0x00, 0x80, 0xE8}};  // mov [eax + 0x52F0D7], 0x80; call
inline constexpr uintptr_t kBossDeathPathCallAt = 0x004249F5;

// In 2, while 0x52FBC0 and the kCameraTurnTimer of the player in kPlayer are
// not 0 (the scene after a hit), every run sets his kCameraLookAt and
// kCameraPlace at one of the boss's helpers (0x424C68..0x424CE5) and, by his
// timer, starts the helpers (below 0x12C, 0x424CEB..0x424DD0), makes particles
// at one (0xB9 to 0x12C, 0x424DE1..0x424E56) and bursts it (below 0x3C,
// 0x424F2F..0x424FCB). kBossScene is on the only path into it; the operands
// of those three reads of kCameraTurnTimer are kBossSceneTimerReads.
inline constexpr Code      kBossScene           = {0x00424C6A, 10, {0xC7, 0x05, 0x00, 0xFC, 0x52, 0x00, 0xC8, 0x00, 0x00, 0x00}};  // mov [0x52FC00], 0xC8
inline constexpr uintptr_t kBossSceneTimerReads[] = {0x00424CED, 0x00424DE3, 0x00424F31};

// In 3, while kPlayer is near the boss (Near, range 0xC8, at
// kBossLowerNearCallAt), the boss's height 0x52FBCC comes down to his y
// (operand kBossLowerYRead) by kFrameTicks (0x425089..0x4250B6); otherwise it
// goes back up (0x4250C1..0x4250E8).
inline constexpr Code      kBossLowerNearCall   = {0x0042506D, 6, {0x68, 0x00, 0xF3, 0x52, 0x00, 0xE8}};  // push kPlayer; call
inline constexpr uintptr_t kBossLowerNearCallAt = 0x00425072;
inline constexpr uintptr_t kBossLowerYRead      = 0x00425090;  // operand of mov ecx, [kPlayer + 4]

// In 4 every run moves the kCameraPlace of the player in kPlayer up by
// kFrameTicks (0x4250F7..0x42510C); the first whose kCameraTurnTimer is below
// 0x78 raises event 1 on the boss and sets 5 (0x425114..0x42512E). In 5 the
// first whose timer is 0 sets his kEventState to 1 (kBossDeathEnd), the
// game's level end (PlayerStep4A0F80, 0x4A1806). kBossPhasesDone is on every
// path after the phases.
inline constexpr Code      kBossDeathEnd        = {0x0042514D, 10, {0xC7, 0x05, 0xC4, 0x0C, 0x83, 0x00, 0x01, 0x00, 0x00, 0x00}};  // mov [kEventState], 1
inline constexpr Code      kBossPhasesDone      = {0x00425180, 6, {0x8B, 0x0D, 0xFC, 0xFB, 0x52, 0x00}};  // mov ecx, [0x52FBFC]

// While 0x52FC00 is 0, a run whose kPlayer is near the boss (Near, range
// 0x190, at kBossAttackNearCallAt) is attacked: a beam, sound 0x87,
// particles and, when the beam's end is near him, PlayerHurt (0x4251B6..
// 0x4253FC).
inline constexpr Code      kBossAttackNearCall  = {0x004251AC, 6, {0x68, 0x00, 0xF3, 0x52, 0x00, 0xE8}};  // push kPlayer; call
inline constexpr uintptr_t kBossAttackNearCallAt = 0x004251B1;

// The sound every run of the script starts first (StartSound 0x67, 0x42449E).
inline constexpr Code      kAmbientSoundCall    = {0x0042449A, 5, {0x6A, 0x00, 0x6A, 0x67, 0xE8}};  // push 0; push 0x67; call
inline constexpr uintptr_t kAmbientSoundCallAt  = 0x0042449E;

}  // namespace ts2::game::addr::boss3
