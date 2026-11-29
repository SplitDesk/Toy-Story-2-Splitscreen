#pragma once
// Boss 5, the fifteenth level played: the game's level 15 (kLevel 15; script
// 0x42FC50, which ends at 0x430913). The bosses are creature records 0, 1
// and 2.

#include <cstdint>

#include "game/addresses/general.hpp"

namespace ts2::game::addr::boss5 {

// The intro's timer, int 0x52FFF8. In 0 the first run whose kPlayer's x is
// below 0xFFFE9427 sets 0x50, turns his camera to the object 0x530038
// (CameraTo at kIntroCallAt), raises his kCameraPlace and kCameraLookAt and
// sets his camera path from them (CameraPath at kIntroPathCallAt;
// 0x43010C..0x43016E). Then it counts by kFrameTicks to 0x3E8, with sounds and
// the bosses' moves at 0x96, 0x118, 0x14F and 0x1AE (0x42FC50..0x42FE23).
// While the kCameraTurnTimer of the player in kPlayer is between 0xF0 and
// 0x168 and the phase 0x530064 is below 3, every run moves his kCameraPlace
// by kFrameTicks (0x430171..0x4301A1). The first run whose timer is below
// 0x1E starts the fight (0x530008, 0x4301A7..0x43028F).
inline constexpr uintptr_t kIntroTimer       = 0x0052FFF8;
inline constexpr Code      kIntroCall        = {0x0043012C, 11, {0xC7, 0x05, 0xF8, 0xFF, 0x52, 0x00, 0x50, 0x00, 0x00, 0x00, 0xE8}};  // mov [kIntroTimer], 0x50; call
inline constexpr uintptr_t kIntroCallAt      = 0x00430136;
inline constexpr Code      kIntroPathCall    = {0x00430163, 7, {0x89, 0x35, 0x04, 0xA5, 0x50, 0x00, 0xE8}};  // mov [kCameraLookAt + 4], esi; call
inline constexpr uintptr_t kIntroPathCallAt  = 0x00430169;

// The phase, int 0x530064, which the bosses' code raises to 3 as they fall.
// In 3 the first run sets 4, turns the camera of the player in kPlayer to the
// boss 0x52FFF4 (CameraTo at kFallenCallAt) and lowers his kCameraLookAt and
// kCameraPlace (0x4305AD..0x4305FD); kFallenSet follows. In 4 the first run
// whose kCameraTurnTimer is 0 sets the level's token bit and 5, turns his
// camera to creature 4 (CameraTo at kEndCallAt), sets his camera path
// (CameraPath at kEndPathCallAt) and ends the level for every player
// (kExitState 1, kFadeTimer 0xF0; 0x430615..0x43070F). In 5 every run moves
// his kCameraPlace by kFrameTicks (0x430718..0x430730). kPhasesDone is on
// every path after the phases.
inline constexpr uintptr_t kPhase            = 0x00530064;
inline constexpr Code      kFallenCall       = {0x004305D8, 2, {0x52, 0xE8}};  // push edx; call
inline constexpr uintptr_t kFallenCallAt     = 0x004305D9;
inline constexpr Code      kFallenSet        = {0x00430602, 5, {0xA1, 0x64, 0x00, 0x53, 0x00}};  // mov eax, [kPhase]
inline constexpr Code      kEndCall          = {0x004306A9, 12, {0x89, 0x0D, 0x74, 0xCA, 0x52, 0x00, 0xA3, 0x10, 0xCB, 0x52, 0x00, 0xE8}};  // mov [0x52CA74], ecx; mov [0x52CB10], eax; call
inline constexpr uintptr_t kEndCallAt        = 0x004306B4;
inline constexpr Code      kEndPathCall      = {0x004306FA, 7, {0x89, 0x15, 0x28, 0xA5, 0x50, 0x00, 0xE8}};  // mov [kCameraPlace + 8], edx; call
inline constexpr uintptr_t kEndPathCallAt    = 0x00430700;
inline constexpr Code      kPhasesDone       = {0x00430736, 6, {0x8B, 0x15, 0x70, 0x9C, 0x55, 0x00}};  // mov edx, [0x559C70]

// The sound every run starts after the fight's timers (StartSound 0xA8, with
// its pitch 0x830E3C; 0x430513..0x430545).
inline constexpr Code      kAmbientSoundCall   = {0x0043053E, 8, {0x66, 0x89, 0x0D, 0x3C, 0x0E, 0x83, 0x00, 0xE8}};  // mov [0x830E3C], cx; call
inline constexpr uintptr_t kAmbientSoundCallAt = 0x00430545;

}  // namespace ts2::game::addr::boss5
