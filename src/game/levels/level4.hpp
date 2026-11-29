#pragma once
// Level 4's script (0x41C640).

#include "game/addresses/general.hpp"
#include "game/addresses/player.hpp"

namespace ts2::game::addr::level4 {

// The truck's turning sound: while the truck turns, each run of the script
// plays sound 0x6E (`push 0x6E; call StartSound`, the calls at
// kTruckSoundCalls: 0x41CA41 in state 1, 0x41CAE5 and 0x41CB08 turning back).
inline constexpr Code      kTruckSoundCall[] = {
    {0x0041CA41, 3, {0x6A, 0x6E, 0xE8}},
    {0x0041CAE5, 3, {0x6A, 0x6E, 0xE8}},
    {0x0041CB08, 3, {0x6A, 0x6E, 0xE8}},
};
inline constexpr uintptr_t kTruckSoundCalls[] = {0x0041CA43, 0x0041CAE7, 0x0041CB0A};

// The boss's talk (0x41D771..0x41D838): with 0x52F804 at 0 and the player
// in kPlayer near the boss (0x49F400 with creature record 0x52D6E0, range
// 0x12C, 0x41D7B2..0x41D7CB), the script starts the talk (StartTalk at
// kBossTalkCallAt, creature 0x18) and sets 0x52F804 to 1; in 1, once
// kTalkTimer reads 0 (0x41D804, operand kBossTalkTimerRead) it sets 2 and the
// fight starts (0x41D815..0x41D82E). kBossStart (`add edx, 0x708`) is on
// every path into it (0x41D771..0x41D797).
inline constexpr Code      kBossStart        = {0x0041D788, 6, {0x81, 0xC2, 0x08, 0x07, 0x00, 0x00}};
inline constexpr Code      kBossTalkCall     = {0x0041D7EC, 1, {0xE8}};
inline constexpr uintptr_t kBossTalkCallAt   = 0x0041D7EC;
inline constexpr uintptr_t kBossTalkTimerRead = 0x0041D806;

// The pistons: the script calls 0x41BC20 for each (0x41CBC2..0x41CC17, the
// calls at kPistonCalls), its fourth argument the piston's node. It runs the
// piston only while the player in kPlayer is within kPistonRange of the node
// (NodePosition and Near, 0x41BC23..0x41BC4C): its cycle counts by
// kFrameTicks (0x41BC62, 0x41BD23), and as it slams the camera shake
// 0x50A510 (in kPlayerState) of the player in kPlayer within 0x1F4 is set by
// his distance (0x41BDEF..0x41BE24).
inline constexpr Code      kPistonCall[] = {
    {0x0041CBDD, 1, {0xE8}},
    {0x0041CBFA, 1, {0xE8}},
    {0x0041CC17, 1, {0xE8}},
};
inline constexpr uintptr_t kPistonCalls[] = {0x0041CBDD, 0x0041CBFA, 0x0041CC17};
inline constexpr int       kPistonRange      = 0x480;

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The dog's wrench mission, in the code every run runs: its talk
    // (0x41D52D, creature 0x1A at 0x52D818, flag at 0x52D858) sets 0x52F2F8
    // to 1, then 2 once the talk is over (0x41D584..0x41D590) with the timer
    // 0x52AD64 at 0x96; 3 once all five wrenches (0x830D4C) are brought
    // (0x41D5F1). In 2, each run takes one from the timer while the byte
    // 0x52F1CB is not 0 (0x41D602..0x41D60B; what sets it is not traced),
    // and below 0x64 the mission goes back to 0 (0x41D61E..0x41D625).
    {0x1A, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The small gate: once a run (0x41C66E..0x41C739), the script tests kPlayer
// against the point (0x51B97, 0xFFFEFB03, 0x5E58E) with 0x49F400 and range
// 0xFA, the call at kGateNearCallAt. Near, the gate's scale kGateScale goes
// down by kGateStep (kGateOpenStep, 0x41C6D3) to 0, and the bytes at
// 0x54F3BC + [0x52F7F0], 0x54F3DC and 0x54F3DE get their near values
// (0x41C6A1..0x41C6CB); far, it goes up by kGateStep (kGateCloseStep,
// 0x41C70A) to 0x1000 and the bytes their far values (0x41C6DA..0x41C702).
// The scale is the y scale of nodes 0x3F and 0x40 (0x41C722, 0x41C739). The
// step is by run, not by kFrameTicks.
inline constexpr Code      kGateNearCall     = {0x0041C695, 1, {0xE8}};
inline constexpr uintptr_t kGateNearCallAt   = 0x0041C695;
inline constexpr Code      kGateOpenStep     = {0x0041C6D3, 5, {0x2D, 0x00, 0x02, 0x00, 0x00}};  // sub eax, 0x200
inline constexpr Code      kGateCloseStep    = {0x0041C70A, 5, {0x05, 0x00, 0x02, 0x00, 0x00}};  // add eax, 0x200
inline constexpr uintptr_t kGateScale        = 0x0052F7D0;
inline constexpr uint32_t  kGateStep         = 0x200;

// The paint: the part 0x41CFFF..0x41D392 (entered only at kPaintStart, from
// 0x41CFB3, 0x41CFD2 and 0x41CFFC). While the mix timer kMixTimer is above 0
// it counts down by kFrameTicks (read at 0x41D156, operand kMixTicksRead).
// Otherwise a player landing on a colour pad (kPlayerSurface 0x20..0x23 with
// kPlayerWord38E and kPlayerWord64C not 0, 0x41D013..0x41D031) with the pour
// timer kPourTimer at 0 presses it: colour 0x52F7C0 = surface - 0x1F,
// kPourTimer 0x3C (kPaintPress, 0x41D042). In a run where kPourTimer is 0x3C
// (0x41D0BC) the colour goes into the can under the pipe: 0x52F80C, then
// 0x52F764 (0x41D0D7..0x41D122). kPourTimer counts down by kFrameTicks
// (0x41D387, operand kPourTicksRead), in the press's own run first. Once it
// is 0 the script checks the can (0x41CFB5..0x41CFD2: 0x52F764 + 2 *
// 0x52F80C ... 4, 8 or 0xC) and sets kMixTimer 0x20 (0x41CFDB).
inline constexpr Code      kPaintStart       = {0x0041CFFF, 6, {0x8B, 0x3D, 0x60, 0xF7, 0x52, 0x00}};  // mov edi, [kMixTimer]
inline constexpr Code      kPaintPress       = {0x0041D042, 10, {0xC7, 0x05, 0xD8, 0xF7, 0x52, 0x00, 0x3C, 0x00, 0x00, 0x00}};
inline constexpr uintptr_t kPourTimer        = 0x0052F7D8;
inline constexpr uintptr_t kMixTimer         = 0x0052F760;
inline constexpr uintptr_t kMixTicksRead     = 0x0041D157;
inline constexpr uintptr_t kPourTicksRead    = 0x0041D389;

// The paint's token: once the three mixes are done (0x52F770 == 7) and
// 0x830D00 is 0, the script calls 0x4A0DB0(3, 0) (`push ebx; push 3; call`,
// the call at kPaintTokenCallAt, 0x41D4BB..0x41D4CF). 0x4A0DB0 marks the
// token out once (0x830CD0 + 0x10 * token, 0x4A0DC9) and, with its second
// argument 0, turns the camera of the player in kPlayer to it (0x4020F0 at
// 0x4A0E16, which sets kPlayerState variables: 0x50A13C, the aim markers,
// 0x52F340, 0x52F348, 0x52F3A4, 0x52F3C6, 0x52F3C8).
inline constexpr Code      kPaintTokenCall   = {0x0041D4CC, 4, {0x53, 0x6A, 0x03, 0xE8}};
inline constexpr uintptr_t kPaintTokenCallAt = 0x0041D4CF;

// The boss (creature callback kBossUpdate, set at 0x406EAD; phase 0x52F804,
// which the script's talk sets): in phase 2 it fires at kPlayer only while
// his y is below kBossZoneTop (0x41B9C6..0x41BA48). The same update is
// boss2::kBossUpdate.
inline constexpr uintptr_t kBossUpdate       = 0x0041B780;
inline constexpr int32_t   kBossZoneTop      = static_cast<int32_t>(0xFFF821DB);

// The paint pool (0x41D6FA..0x41D76B): each run whose kPlayer is in its box
// (0x49F460 at 0x41D713) with y above 0xFFFF7275 puts him in its liquid
// (height 0x53C628, kind 0x53C5E8 2, both in kPlayerState) and sets
// 0x52F7D4; a run whose kPlayer is out of it while 0x52F7D4 is set gives him
// footprints (0x53C60C = 0xB40018: 0xB4 ticks of kind 0x18, counted down by
// 0x4A31E3..0x4A31FC) and clears it. One 0x52F7D4 for all players gave the
// footprints to the players out of the pool after a run of one in it; each
// player keeps his own (level start sets it 0, 0x41C2BE).
inline constexpr Block kPlayerVars[] = {
    {0x0052F7D4, 4},
};

}  // namespace ts2::game::addr::level4
