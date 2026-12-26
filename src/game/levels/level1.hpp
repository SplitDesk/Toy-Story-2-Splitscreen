#pragma once
// Level 1's script (0x417680).

#include "game/addresses/general.hpp"

namespace ts2::game::addr::level1 {

// Its area sections: tests at 0x417690, 0x417A5A, 0x417E56, 0x41823D (edi =
// 3, 0x417A55), 0x41839C, 0x41841E.
inline constexpr AreaSection kAreaSections[] = {
    {1, {0x0041769A, 5, {0xBF, 0x50, 0x00, 0x00, 0x00}}, {0x00417945, 7, {0x66, 0x39, 0x1D, 0x0E, 0xC7, 0x53, 0x00}}, false},
    {4, {0x00417A63, 5, {0x68, 0x80, 0x02, 0x00, 0x00}}, {0x00417E56, 7, {0x83, 0x3D, 0xA0, 0xDE, 0x54, 0x00, 0x02}}, false},
    {2, {0x00417E63, 5, {0xA1, 0xE4, 0xC5, 0x53, 0x00}}, {0x0041823D, 6, {0x39, 0x3D, 0xA0, 0xDE, 0x54, 0x00}}, false},
    {3, {0x00418249, 5, {0xA1, 0xFC, 0xF4, 0x52, 0x00}}, {0x00418386, 5, {0x68, 0x7C, 0x0F, 0x4F, 0x00}}, false},
    {5, {0x004183A1, 6, {0x8B, 0x0D, 0x8C, 0xF5, 0x52, 0x00}}, {0x0041841E, 7, {0x83, 0x3D, 0xA0, 0xDE, 0x54, 0x00, 0x06}}, false},
    {6, {0x00418427, 5, {0x68, 0x00, 0x0A, 0x00, 0x00}}, {0x0041849A, 6, {0x8B, 0x0D, 0xD4, 0xF2, 0x52, 0x00}}, true},
};

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The RC car's race: its talk (0x418057, creature 0x1D at 0x52D9EC) sets
    // 0x52F2F8 to 1, then 2 while racing (0x4180B1), 3 once won (0x418237).
    // The area 2 section counts the laps from kPlayer (0x4180CD..0x418145);
    // HudBuild shows them while it is 1 or 2 (0x49FDC6..0x49FDD4: the HUD
    // timer 0x52C830, kept per player). The cancel (0x41858A..0x4185C5): while
    // 0x52F2F8 is not 0, the area is not 2, the car is not in view (0x52DA2C &
    // kCreatureInView) and its token is not given (0x830CF0), the race goes
    // back to 0 and the car to its start (0x406CD0).
    {0x1D, 0x0052F2F8, 1, 2, 2, {0x0041858A, 5, {0xA1, 0xA0, 0xDE, 0x54, 0x00}}},
};

// The spring on object 3 in area 4: every run whose player is on the ground
// (0x52F38E not 0) and object 3 has kObjectStoodOn without kObjectTouched
// (ObjectFlags at kStandTestCallAt, then 0x4885A0 at 0x417D8A for the top
// face) throws the player in kPlayer up (0x434090 at 0x417DC5, 0x417D71..
// 0x417DD9).
inline constexpr Code      kStandTestCall    = {0x00417D7A, 2, {0x57, 0xE8}};  // push edi (3); call ObjectFlags
inline constexpr uintptr_t kStandTestCallAt  = 0x00417D7B;

// The spring on kPlayerSurface 8 in area 3 (0x418282..0x41836F, entered at
// kSpringStart, left at kSpringEnd, where every path meets): with 0x52F38E
// and kPlayerWord64C not 0 and the count kSpringCount 0, the player in
// kPlayer on it starts the count at 2 (0x418282..0x4182AE); while above 0
// it grows by kFrameTicks (read at kSpringTicksReads) and as it passes
// kSpringThrowCount (6) the player in kPlayer is thrown up (0x434090 at
// 0x418309); past 0x20 it goes to -0x20 and back up to 0 by kFrameTicks.
inline constexpr Code      kSpringStart      = {0x00418282, 7, {0x66, 0x39, 0x2D, 0x8E, 0xF3, 0x52, 0x00}};  // cmp [0x52F38E], bp
inline constexpr Code      kSpringEnd        = {0x0041836F, 6, {0x55, 0x68, 0xE0, 0x06, 0x00, 0x00}};        // push ebp; push 0x6E0
// Inside the throw block: `push 2; push -0x1280` (0x4182FC, reached only by
// falling through from 0x4182F2).
inline constexpr Code      kSpringThrow      = {0x004182FC, 7, {0x6A, 0x02, 0x68, 0x80, 0xED, 0xFF, 0xFF}};
inline constexpr uintptr_t kSpringCount      = 0x0052F4FC;
inline constexpr int32_t   kSpringArea       = 3;
inline constexpr int32_t   kSpringThrowCount = 6;
inline constexpr int32_t   kSpringSurface    = 8;
// The operands of mov ecx, [kFrameTicks] and add eax, [kFrameTicks].
inline constexpr uintptr_t kSpringTicksReads[] = {0x004182C5, 0x0041835C};

// The tin robot, the level's boss (creature callback kRobotUpdate, set at
// 0x406E12). Its update tests whether kPlayer is in its zone, a rectangle
// about its home (+0x50 x, +0x58 z) turned by its definition's int16 at
// kZoneAngle (sine index angle * 8) with half sizes int16 at kZoneHalfX and
// kZoneHalfZ << 8 (0x416C55..0x416CF3):
//   dx = (x - homeX) >> 5, dz = (z - homeZ) >> 5,
//   in = ((cos * dx - sin * dz) >> 7) + halfX below 2 * halfX (unsigned) and
//        ((cos * dz + sin * dx) >> 7) + halfZ below 2 * halfZ (unsigned),
// with sin and cos from kSinTable >> 2 (a bit of its update's argument, +6
// bit 0, also counts as in; 0x416C42). Out of the zone in its chase (state 2)
// it goes back to its program [0x4E02D8] + 0x14 (0x416E91..0x416EA6); in it
// (with state != 7 and unsigned kPlayer.y > kRobotCameraMinY):
// - in phase 0 (kRobotPhase) it starts its talk (StartTalk at kBossTalkCallAt,
//   0x416E2E..0x416E65) and sets phase 1; area 5's script transitions phase 1
//   to 2 once kTalkTimer reads 0 (0x4183C4..0x4183DF, operand kBossTalkTimerRead);
// - in phase 2 it writes its position to kRobotCameraFocus (0x50A118..0x50A120,
//   in kPlayerState, 0x416E71..0x416E89) so CameraUpdate turns kPlayer's
//   camera toward it;
// - and it shows its token in state 7 (0x416CFB..0x416D22).
inline constexpr uintptr_t kRobotUpdate      = 0x00416AB0;
inline constexpr uintptr_t kRobotPhase       = 0x0052F578;
inline constexpr uintptr_t kRobotCameraFocus = 0x0050A118;  // int32 x, y, z in kPlayerState
inline constexpr uint32_t  kRobotCameraMinY  = 0xFFFCDEC6u;
// After the in-zone / out-of-zone branches join (esi = creature):
// movsx eax, word ptr [esi + 0x7e]; sub eax, 9
inline constexpr Code      kRobotAfterZone   = {0x00416EAC, 7, {0x0F, 0xBF, 0x46, 0x7E, 0x83, 0xE8, 0x09}};
inline constexpr Code      kBossTalkCall     = {0x00416E5B, 3, {0x6A, 0x08, 0xE8}};  // push 8; call StartTalk
inline constexpr uintptr_t kBossTalkCallAt   = 0x00416E5D;
inline constexpr Code      kBossStart        = {0x004183C4, 5, {0xA1, 0x78, 0xF5, 0x52, 0x00}};  // mov eax, [kRobotPhase]
inline constexpr uintptr_t kBossTalkTimerRead = 0x004183D3;
inline constexpr uint32_t  kHomeX            = 0x50;
inline constexpr uint32_t  kHomeZ            = 0x58;
inline constexpr uint32_t  kZoneHalfX        = 0x14;  // in the definition
inline constexpr uint32_t  kZoneHalfZ        = 0x16;
inline constexpr uint32_t  kZoneAngle        = 0x18;

}  // namespace ts2::game::addr::level1
