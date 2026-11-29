#pragma once
// Level 13's script (0x42CA60, which ends at 0x42D3C4).

#include <cstdint>

#include "game/addresses/general.hpp"
#include "game/addresses/player.hpp"

namespace ts2::game::addr::level13 {

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The weights, in the code every run runs: the first talk (StartTalk at
    // 0x42D049, creature 5 at 0x52CB4C, flag at 0x52CB8C) sets 0x52F2F8 to 1
    // (and 0x830D4C 0, 0x42D051), then 2 once the player's kTalkTimer reads 0
    // with the HUD timer 0x52AD64 at 0xA0 (0x42D0A0..0x42D0B6). In 2 the
    // timer runs down each frame the byte 0x52F1CB is set (0x42D119..
    // 0x42D122); below 0x64 it ends (0, 0x42D128..0x42D16A). A talk while it
    // is not 0 wins once 0x830D4C is 5 or more (3, 0x42D0C2..0x42D10C).
    {5, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The two balancing wings: while kPlayerArea is 2, 4 or 5 each run tilts
// collision objects 3 and 4 (TiltObject at kTiltCallsAt, nodes 6 and 7) by
// kFrameTicks (0x49ECFC..0x49ED72), keeping their angles in 0x52FF20 and
// 0x52FF24 (0x42CA60..0x42CAD7).
inline constexpr Code      kTiltCall[] = {
    {0x0042CA90, 3, {0x6A, 0x03, 0xE8}},
    {0x0042CABF, 3, {0x6A, 0x04, 0xE8}},
};
inline constexpr uintptr_t kTiltCallsAt[] = {0x0042CA92, 0x0042CAC1};

// Tests of the objects the player in kPlayer lands on (ObjectFlags & 2, with
// 0x53C64C not 0), each throwing him up (0x434090) with sound 0x1C: the two
// pads, objects 0 (0x42CD1C) and 0xE (0x42CD75), and the moving platforms
// (0x42C72C, in 0x42C3E0).
inline constexpr Code      kStandTestCall[] = {
    {0x0042CD1B, 2, {0x53, 0xE8}},
    {0x0042CD73, 3, {0x6A, 0x0E, 0xE8}},
    {0x0042C72B, 2, {0x51, 0xE8}},
};
inline constexpr uintptr_t kStandTestCallsAt[] = {0x0042CD1C, 0x0042CD75, 0x0042C72C};
// Their throws: 0x434090 (vertical speed, 2) sets the vertical speed and jump
// state of the player in kPlayer (0x434090..0x4340CB, all in kPlayerState),
// after the script set his kPlayerWord64C to 0.
inline constexpr Code      kThrowCall[] = {
    {0x0042CD41, 7, {0x89, 0x1D, 0x4C, 0xC6, 0x53, 0x00, 0xE8}},  // mov [kPlayerWord64C], ebx; call
    {0x0042CD95, 7, {0x89, 0x1D, 0x4C, 0xC6, 0x53, 0x00, 0xE8}},
    {0x0042C74F, 6, {0x68, 0x00, 0xF4, 0xFF, 0xFF, 0xE8}},        // push -0xC00; call
};
inline constexpr uintptr_t kThrowCallsAt[] = {0x0042CD47, 0x0042CD9B, 0x0042C754};

// 0x48B660 (collision entry, x, y, z) adds a push to the player's collision
// body (+0x16.. of entry 0 at 0x729180, kPlayerState) and grows the ramp
// 0x7295A0 by 0x100 (0x48B6DC..0x48B737): each call pushes once. The script
// pushes the player in kPlayer up in the fans' air (area 4, 0x42CCEF) and
// along the conveyors by his kPlayerSurface 0x20..0x24 (0x42CED7..0x42CF50).
inline constexpr Code      kPushCall[] = {
    {0x0042CCED, 3, {0x6A, 0x00, 0xE8}},
    {0x0042CEE7, 2, {0x53, 0xE8}},
    {0x0042CF00, 2, {0x53, 0xE8}},
    {0x0042CF19, 2, {0x53, 0xE8}},
    {0x0042CF36, 2, {0x53, 0xE8}},
    {0x0042CF4F, 2, {0x53, 0xE8}},
};
inline constexpr uintptr_t kPushCallsAt[] = {0x0042CCEF, 0x0042CEE8, 0x0042CF01, 0x0042CF1A, 0x0042CF37, 0x0042CF50};

// The five moving platforms (the luggage, 0x42C3E0 with the index and the
// speed 0x7D, at kPlatformCallsAt), each 0x20 bytes from 0x52FE48: path
// position +0, speed +4, last x +8 and z +0xC (0x52FE50, 0x52FE54), object
// +0x10. Each run speeds it up by kFrameTicks and, once its speed is above
// half, takes it as stuck when its x and z are those the last run left
// (0x42C4D7..0x42C507): it turns back (0x42C517), or, for platforms 2 and 3,
// both go back to the path's end (0x42C524..0x42C5B4). Each run then keeps
// its x and z (0x42C5D0, 0x42C5E7).
inline constexpr Code      kPlatformCall[] = {
    {0x0042CE39, 4, {0x6A, 0x7D, 0x53, 0xE8}},
    {0x0042CE41, 5, {0x6A, 0x7D, 0x6A, 0x01, 0xE8}},
    {0x0042CE4A, 5, {0x6A, 0x7D, 0x6A, 0x02, 0xE8}},
    {0x0042CE58, 4, {0x6A, 0x7D, 0x55, 0xE8}},
    {0x0042CE60, 5, {0x6A, 0x7D, 0x6A, 0x04, 0xE8}},
};
inline constexpr uintptr_t kPlatformCallsAt[] = {0x0042CE3C, 0x0042CE45, 0x0042CE4E, 0x0042CE5B, 0x0042CE64};
inline constexpr uintptr_t kPlatformLastX    = 0x0052FE50;
inline constexpr uintptr_t kPlatformSize     = 0x20;

// The fans, while the byte 0x54DA10 is set (0x42CADA): their power 0x52FF18
// moves by 2 towards 0 or 0x80 by the half its turn 0x52FF28 is in, on every
// run (0x42CAFF..0x42CB2A; the store's operand is kFanPowerStore), and turns
// the nodes 0..3 by it and kFrameTicks (0x42CB30..0x42CBA4; kFanPowerUsed is
// where the paths meet). In kPlayerArea 4, for each air point of the list
// 0x559C74 the power is flipped (0x80 - power, 0x42CBCE..0x42CBDE), the air
// makes particles (0x42C810 at kAirParticleCallAt) and pushes kPlayer up
// inside it.
inline constexpr uintptr_t kFanPower         = 0x0052FF18;
inline constexpr uintptr_t kFanPowerStore    = 0x0042CB2C;
inline constexpr Code      kFanPowerUsed     = {0x0042CB30, 8, {0x8B, 0xC1, 0x8B, 0x35, 0x38, 0xFF, 0x52, 0x00}};  // mov eax, ecx; mov esi, [0x52FF38]
inline constexpr Code      kAirParticleCall  = {0x0042CC26, 2, {0x50, 0xE8}};
inline constexpr uintptr_t kAirParticleCallAt = 0x0042CC27;
inline constexpr int       kAirArea          = 4;

// The nodes 0x10..0x13 are shown while the player in kPlayer is in
// kPlayerArea 3 and hidden otherwise, 0x52FE40 holding which
// (0x42CE69..0x42CECD).
inline constexpr int       kAreaNodesArea    = 3;
inline constexpr int       kAreaNodesFirst   = 0x10;
inline constexpr int       kAreaNodesEnd     = 0x14;
inline constexpr uintptr_t kAreaNodesShown   = 0x0052FE40;

// The boss's talk, 0x52FF1C. In 0 the first run whose kPlayer is within 0x12C
// of creature 32 (0x52DBC0), with y below 0xFFFC99F2 and 0x52F38E set, sets
// 1 and starts the talk (StartTalk at kBossTalkCallAt); in 1 the first run
// whose kTalkTimer reads 0 (operand kBossTalkTimerRead) sets 2 (0x42D1CF..
// 0x42D206); from 3 it counts by kFrameTicks to 0x78 and goes to the boss
// (0x4A0DB0, 0x42D22F). kBossStart is on every path after the wings.
inline constexpr Code      kBossStart        = {0x0042CADA, 5, {0xA0, 0x10, 0xDA, 0x54, 0x00}};  // mov al, [0x54DA10]
inline constexpr Code      kBossTalkCall     = {0x0042D1B3, 11, {0xC7, 0x05, 0x1C, 0xFF, 0x52, 0x00, 0x01, 0x00, 0x00, 0x00, 0xE8}};  // mov [0x52FF1C], 1; call
inline constexpr uintptr_t kBossTalkCallAt   = 0x0042D1BD;
inline constexpr uintptr_t kBossTalkTimerRead = 0x0042D1D1;

// The script's first instruction, on every run.
inline constexpr Code      kScriptStart      = {0x0042CA60, 5, {0xA1, 0x8C, 0x2A, 0x5D, 0x00}};  // mov eax, [kPlayerArea]

}  // namespace ts2::game::addr::level13
