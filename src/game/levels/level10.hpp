#pragma once
// Level 10's script (0x425F60).

#include <cstdint>

#include "game/addresses/general.hpp"
#include "game/addresses/player.hpp"

namespace ts2::game::addr::level10 {

// Its area section tests kPlayerArea: areas 7 and 0xC at 0x427B17 (fire
// spouts by timers 0x52FC2C, 0x52FC64, 0x52FC60 and kFrameTicks,
// 0x427B2F..0x427D60). The section is entered by either area; it is listed
// as area 7.
inline constexpr AreaSection kAreaSections[] = {
    {7, {0x00427B2F, 6, {0x8B, 0x0D, 0xD4, 0xF2, 0x52, 0x00}}, {0x00427D6A, 6, {0x8B, 0x35, 0x4C, 0xFC, 0x52, 0x00}}, false, kPlayerArea, true},
};

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The token race down the shaft, in the code every run runs: its talk
    // (StartTalk at 0x4280A2, creature 0x16 at 0x52D5A8) sets 0x52F2F8 to 1,
    // then 2 once the player's kTalkTimer reads 0 (0x4280B4..0x4280EE). In 2
    // a run counts its HUD timer 0x52AD64 down each frame the byte 0x52F1CB is
    // set, to 0x63 at once when kPlayer is in the box at the bottom; below
    // 0x64 the race ends (0 and 0x4A0E60(2), 0x4280FE..0x42817D).
    {0x16, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The button puzzle (kPlayerSurface 0, 1, 2 under the player in kPlayer,
// 0x426F51..0x427014): a landing (0x52F38E and 0x53C64C not 0) presses the
// button under him while 0x52FC24 is set and clears it; being in the air
// (0x53C64C 0) sets it again (0x4270D8..0x4270E4). Once solved (0x52FC14 bit
// 4) it is a timer (0x42715C..0x42716F).
inline constexpr Block kPlayerVars[] = {
    {0x0052FC24, 4},
};

// The vents: for each of three point lists (0x559C80, 0x559C84, 0x559C88), a
// run whose kPlayer is near a point (Near, range 0x480, at kVentNearCallsAt)
// makes its steam there and, the frame the timer 0x52FCD0 passes 0x78
// (0x52FC5C, 0x4260DF..0x42611F), its puff and sound 0x8B (0x426143..0x426517).
inline constexpr Code      kVentNearCall[] = {
    {0x0042616E, 6, {0x51, 0x89, 0x44, 0x24, 0x34, 0xE8}},  // push ecx; mov [esp + 0x34], eax; call
    {0x004262AE, 6, {0x51, 0x89, 0x44, 0x24, 0x34, 0xE8}},
    {0x0042640D, 6, {0x51, 0x89, 0x44, 0x24, 0x34, 0xE8}},
};
inline constexpr uintptr_t kVentNearCallsAt[] = {0x00426173, 0x004262B3, 0x00426412};

// The air columns (point lists 0x559C90, 0x559C98, 0x559C74, 0x559C70,
// 0x426643..0x426D82): a run whose kPlayer is in one lifts him, his
// vertical speed 0x52F36C by kFrameTicks (read at kColumnTicksReads), and
// shows its air near him (0x425EB0, kColumnAir: particles and a sound).
inline constexpr uintptr_t kColumnTicksReads[] = {0x004267D2, 0x0042694F, 0x00426B29, 0x00426CFE};
inline constexpr Code      kColumnAir        = {0x00425EB0, 6, {0x53, 0x56, 0x8B, 0x74, 0x24, 0x0C}};

// Sounds the game starts every frame, once for its one player, that every run
// started: at a place, the air of a column near kPlayer (0x8C in 0x425EB0,
// 0x425ED4) and the big fan's near him (0x8C, 0x426E07); for him, the lifts'
// hum by his collision's 0x72D2A4 (0x90 and 0x8F between the lift's node and
// kCamera, 0x427437, 0x4274B5) and the fans' while his boss health bar shows
// and 0x52FC34 is not 0 (0x8C, 0x427EF2, 0x427ED3..0x427EF2).
inline constexpr Code      kPlaceSoundCall[] = {
    {0x00425ECB, 10, {0x66, 0xC7, 0x05, 0x3C, 0x0E, 0x83, 0x00, 0x00, 0x14, 0xE8}},  // mov [0x830E3C], 0x1400; call
    {0x00426E00, 8, {0x66, 0x89, 0x0D, 0x3C, 0x0E, 0x83, 0x00, 0xE8}},              // mov [0x830E3C], cx; call
};
inline constexpr uintptr_t kPlaceSoundCallsAt[] = {0x00425ED4, 0x00426E07};
inline constexpr Code      kFrameSoundCall[] = {
    {0x00427433, 5, {0x89, 0x4C, 0x24, 0x38, 0xE8}},              // mov [esp + 0x38], ecx; call
    {0x004274AF, 7, {0x51, 0x68, 0x8F, 0x00, 0x00, 0x00, 0xE8}},  // push ecx; push 0x8F; call
    {0x00427EEC, 7, {0x66, 0xA3, 0x3C, 0x0E, 0x83, 0x00, 0xE8}},  // mov [0x830E3C], ax; call
};
inline constexpr uintptr_t kFrameSoundCallsAt[] = {0x00427437, 0x004274B5, 0x00427EF2};

// Once the puzzle is solved, two lifts run along their paths and stop while
// the player in kPlayer hangs from them (kHangObject): object 1 or one in
// the list kLift1Hangs (0x4272B9..0x427682), object 0 or one in kLift0Hangs
// (0x427682..0x427A62). kLift1Hang and kLift0Hang load kHangObject.
inline constexpr Code      kLift1Hang        = {0x004272B9, 6, {0x8B, 0x0D, 0x80, 0x9E, 0x55, 0x00}};  // mov ecx, [kHangObject]
inline constexpr Code      kLift0Hang        = {0x00427682, 6, {0x8B, 0x15, 0x80, 0x9E, 0x55, 0x00}};  // mov edx, [kHangObject]
inline constexpr int       kLift1            = 1;
inline constexpr int       kLift0            = 0;
inline constexpr uintptr_t kLift1Hangs       = 0x004F3616;  // int16 objects, -1 ends
inline constexpr uintptr_t kLift0Hangs       = 0x004F362A;

// The boss (update 0x425700) and its phase, int 0x52FC4C. In 0 the first run
// with 0x52F38E not 0 and kPlayer's y above -0x1C2509 and below -0x1AC1C9 sets 1
// and starts the boss's talk (StartTalk at kBossTalkCallAt, 0x427D74..
// 0x427DB4); in 1 the first run whose kTalkTimer reads 0 (0x427DC7, operand
// kBossTalkTimerRead) sets 2 and the fight starts (0x427DD3..0x427E03).
// kBossStart is at the script's start, before every run reaches it.
inline constexpr Code      kBossStart        = {0x00425F70, 8, {0xC7, 0x44, 0x24, 0x14, 0xFF, 0xFF, 0xFF, 0x7F}};  // mov [esp + 0x14], INT32_MAX
inline constexpr Code      kBossTalkCall     = {0x00427DAA, 11, {0xC7, 0x05, 0x4C, 0xFC, 0x52, 0x00, 0x01, 0x00, 0x00, 0x00, 0xE8}};  // mov [0x52FC4C], 1; call
inline constexpr uintptr_t kBossTalkCallAt   = 0x00427DB4;
inline constexpr uintptr_t kBossTalkTimerRead = 0x00427DC9;

// The script's start, on every run (mov eax, [0x559CA4]).
inline constexpr Code      kScriptStart      = {0x00425F63, 5, {0xA1, 0xA4, 0x9C, 0x55, 0x00}};

// The boss's update (creature callback kBossUpdate, set at 0x406F2C) fights
// kPlayer only while his y is above kBossZoneBottom (0x4257F3..0x425803;
// its bar too, 0x42596C).
inline constexpr uintptr_t kBossUpdate       = 0x00425700;
inline constexpr int32_t   kBossZoneBottom   = static_cast<int32_t>(0xFFE3DAF7);

}  // namespace ts2::game::addr::level10
