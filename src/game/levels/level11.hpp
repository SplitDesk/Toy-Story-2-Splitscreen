#pragma once
// Level 11's script (0x42A130).

#include <cstdint>

#include "game/addresses/general.hpp"
#include "game/addresses/player.hpp"

namespace ts2::game::addr::level11 {

// Its area sections: kCameraArea 2 at 0x42AAF9 (the cannon, timers 0x52FD80
// and 0x52FDF4 by kFrameTicks, ParticleAdd at 0x42AB70; its second shot's
// code is at 0x42AC72..0x42AC8B); kPlayerArea 5 at 0x42AEC3 (a texture's
// scroll 0x52FDA8 by kFrameTicks); kPlayerArea 4 at 0x42AFFA (particles from
// the table 0x4F3ED4 by the timer 0x52FDB0).
inline constexpr AreaSection kAreaSections[] = {
    {2, {0x0042AB02, 6, {0x8B, 0x0D, 0xD4, 0xF2, 0x52, 0x00}}, {0x0042AB81, 5, {0xA1, 0x54, 0xFD, 0x52, 0x00}}, false, kCameraArea, true},
    {5, {0x0042AECC, 6, {0x8B, 0x0D, 0xA8, 0xFD, 0x52, 0x00}}, {0x0042AF19, 7, {0xF6, 0x05, 0x64, 0xDB, 0x52, 0x00, 0x02}}, false, kPlayerArea},
    {4, {0x0042B008, 5, {0xA1, 0xB0, 0xFD, 0x52, 0x00}}, {0x0042B065, 7, {0x83, 0x3D, 0x48, 0xC6, 0x53, 0x00, 0x02}}, false, kPlayerArea},
};

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The horseshoes, in the code every run runs: the first talk (StartTalk
    // at 0x42A98A, creature 2 at 0x52C978) sets 0x52F2F8 to 1 (and 0x830D4C,
    // 0x42A992), then 2 once the player's kTalkTimer reads 0 (0x42A9E7..
    // 0x42A9FE). In 2 the HUD timer 0x52AD64 runs down each frame the byte
    // 0x52F1CB is set (0x42AA9B), to 0x63 at once when kCameraArea is not 1,
    // 4 or 8; below 0x64 it ends (0, 0x42AA74..0x42AAE4). A talk while it is
    // not 0 wins once 0x830D4C is 5 or more (3, 0x42AA0A..0x42AA63).
    {2, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The turrets (0x4295B0, kTurretCallsAt with an area, two nodes and a bit of
// 0x52FD48): each whose area is kPlayerArea and that is within kTurretRange
// of kPlayer (Near at 0x4295E8) hurts him when within 0x32 (0x429604), smokes
// while its bit is set (0x429657, inferred destroyed), else turns toward him
// by kFrameTicks * 8 (read at kTurretTicksReads) and calls 0x428700, which
// fires along its angle at his height (ParticleAdd kind 0x5C, touch type 4,
// damage 8) while the timer kTurretTimer is above 1000 (read at
// kTurretTimerRead). The script advances the timer by kFrameTicks
// (0x42A5AB..0x42A5C3); above 300 it gains 1000 (0x42A5CD) and, after the
// turrets, above 1000 it loses 1300 (0x42A639..0x42A64A): one shot each per
// volley. It is reset at the level's start (0x429F42).
inline constexpr Code      kTurretCall[] = {
    {0x0042A5EB, 6, {0xA3, 0xF8, 0xFD, 0x52, 0x00, 0xE8}},  // mov [0x52FDF8], eax; call
    {0x0042A5FB, 3, {0x6A, 0x02, 0xE8}},
    {0x0042A608, 3, {0x6A, 0x05, 0xE8}},
    {0x0042A615, 3, {0x6A, 0x04, 0xE8}},
    {0x0042A625, 3, {0x6A, 0x01, 0xE8}},
    {0x0042A632, 3, {0x6A, 0x02, 0xE8}},
};
inline constexpr uintptr_t kTurretCallsAt[] = {0x0042A5F0, 0x0042A5FD, 0x0042A60A, 0x0042A617, 0x0042A627, 0x0042A634};
inline constexpr int       kTurretNodes[]    = {0x32, 0x33, 0x34, 0x35, 0x36, 0x3A};  // their first node, in call order
inline constexpr int       kTurretRange      = 0x480;
// 0x428700 fires only when kPlayer is 0x7D0 or more from the turret, in units
// of 32 across x and z, each with a random offset of -0x80..0x7F times 0x80
// (0x428715..0x428793).
inline constexpr int64_t   kTurretNearest    = 0x7D0 * 32;
inline constexpr uintptr_t kTurretTimer      = 0x0052FD8C;
inline constexpr int32_t   kTurretVolley     = 1000;  // 0x428709: fires while the timer is above it
inline constexpr uintptr_t kTurretTimerRead  = 0x00428702;
inline constexpr uintptr_t kTurretTicksReads[] = {0x0042972B, 0x00429744};

// The bathroom's water: the switches set the target 0x52FD30 (0x42A325..
// 0x42A37C, 0x429B80) and each run moves the level 0x52FDFC to it by
// kFrameTicks (0x42A184..0x42A20B). While the level is not 0 each run turns
// the player's water on (kWaterOn 1) at the height 0x53C628 = level +
// 0x2EA18 (0x42A225..0x42A231), with no area test, then places the water's
// surface and shows it by the camera's height (0x428C80 at
// kWaterSurfaceCallsAt: its nodes, mask 0x52FD3C, all hidden while kCamera's
// y is below 0x53C628); at 0 it turns the water off (0, 0x42A215) and hides
// the surface. A run whose kPlayer is within 0x80 of the doorway
// (0x2CC2E, 0x2EE2B, 0xFFFD03FD; Near at kDoorNearCallAt) sets the target to
// 0 (0x42A496). The bathroom is kPlayerArea 5 (log a8ac5902: the switch and
// the doorway in area 5, area 7 outside).
inline constexpr int       kBathroomArea     = 5;
inline constexpr uintptr_t kWaterOn          = 0x0053C5E8;  // in kPlayerState
inline constexpr Code      kWaterOnSet       = {0x0042A237, 5, {0xBE, 0xE8, 0x3F, 0x4F, 0x00}};  // after it: mov esi, 0x4F3FE8
inline constexpr Code      kWaterSurfaceCall[] = {
    {0x0042A288, 5, {0x8B, 0x4E, 0x08, 0x51, 0xE8}},  // mov ecx, [esi + 8]; push ecx; call
    {0x0042A215, 7, {0x89, 0x1D, 0xE8, 0xC5, 0x53, 0x00, 0xE8}},  // mov [kWaterOn], ebx; call (with 0)
};
inline constexpr uintptr_t kWaterSurfaceCallsAt[] = {0x0042A28C, 0x0042A21B};
inline constexpr Code      kDoorNearCall     = {0x0042A478, 9, {0xC7, 0x44, 0x24, 0x34, 0xFD, 0x03, 0xFD, 0xFF, 0xE8}};
inline constexpr uintptr_t kDoorNearCallAt   = 0x0042A480;

// The player in kPlayer's carry timer (int16 0x52F398, set to 0x384 when he
// picks something up, 0x4A5147): while it is not 0 the script turns
// collision object 0x19 off and 0x1A on, and back when it is 0 (0x42A13B..
// 0x42A17E, 0x52FDC0). kCarryRead is the operand of that test.
inline constexpr uintptr_t kCarryTimer       = 0x0052F398;
inline constexpr uintptr_t kCarryRead        = 0x0042A13E;

// The water level 0x52FDFC moves to 0x52FD30 by kFrameTicks with the sound
// 0x95 every frame it moves (0x42A19A..0x42A20B).
inline constexpr Code      kWaterSoundCall[] = {
    {0x0042A1A9, 7, {0x56, 0x68, 0x95, 0x00, 0x00, 0x00, 0xE8}},  // push esi; push 0x95; call
    {0x0042A1DA, 7, {0x56, 0x68, 0x95, 0x00, 0x00, 0x00, 0xE8}},
};
inline constexpr uintptr_t kWaterSoundCallsAt[] = {0x0042A1AF, 0x0042A1E0};

// Tests of the objects the player in kPlayer lands on (ObjectFlags & 3 == 2,
// with 0x53C64C -0x28 or 0x52F38E not 0): the two button lists (0x42A2B7,
// 0x42A335), the spring, object 0xC, that throws him (0x42A65A, 0x434090 at
// 0x42A6A6), the switches (0x429A8F, in 0x429910) and the floating platforms
// (0x429FED, in 0x429FB0).
inline constexpr Code      kStandTestCall[] = {
    {0x0042A2B6, 2, {0x52, 0xE8}},
    {0x0042A334, 2, {0x50, 0xE8}},
    {0x0042A658, 3, {0x6A, 0x0C, 0xE8}},
    {0x00429A8E, 2, {0x52, 0xE8}},
    {0x00429FEC, 2, {0x55, 0xE8}},
};
inline constexpr uintptr_t kStandTestCallsAt[] = {0x0042A2B7, 0x0042A335, 0x0042A65A, 0x00429A8F, 0x00429FED};

// The boss's phase, int 0x52FD40. In 0 the first run whose kPlayer is in the
// box (0x49F460 at 0x42ABD8) with y below 0x1F448 sets 1 and starts the
// boss's talk (StartTalk at kBossTalkCallAt); in 1 the first run whose
// kTalkTimer reads 0 (0x42AC14, operand kBossTalkTimerRead) sets 2 and the
// fight starts (0x42AC21..0x42AC52). kBossStart is at the script's start.
inline constexpr Code      kBossStart        = {0x0042A145, 5, {0xBE, 0x01, 0x00, 0x00, 0x00}};  // mov esi, 1
inline constexpr Code      kBossTalkCall     = {0x0042ABFD, 7, {0x89, 0x35, 0x40, 0xFD, 0x52, 0x00, 0xE8}};  // mov [0x52FD40], esi; call
inline constexpr uintptr_t kBossTalkCallAt   = 0x0042AC03;
inline constexpr uintptr_t kBossTalkTimerRead = 0x0042AC15;
// The boss's update (creature callback kBossUpdate, set at 0x406F97) lets
// bolts hit it (def flags 7, 0x428359 or 0x4283A4) only while kPlayer's y is
// from kBossHitLow to kBossHitHigh and its hit timer 0x52FD10 is 0;
// otherwise bolts pass through it (def flags 4) and it goes back to its home
// (+0x5C, +0x64 from +0x50, +0x58) (0x428383..0x4283BB).
inline constexpr uintptr_t kBossUpdate       = 0x004282D0;
inline constexpr int32_t   kBossHitLow       = 0x1BCA1;
inline constexpr int32_t   kBossHitHigh      = 0x22405;

// The script's start, on every run (mov eax, [0x52FDC0]).
inline constexpr Code      kScriptStart      = {0x0042A130, 5, {0xA1, 0xC0, 0xFD, 0x52, 0x00}};

}  // namespace ts2::game::addr::level11
