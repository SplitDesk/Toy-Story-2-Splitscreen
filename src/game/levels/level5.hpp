#pragma once
// Level 5's script (0x41E880).

#include "game/addresses/general.hpp"

namespace ts2::game::addr::level5 {

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The dog's bone mission, in the code every run runs: its talk (0x41FB4E,
    // creature 0x12 at 0x52D338, flag at 0x52D378) sets 0x52F2F8 to 1, then
    // 2 once the talk is over (0x41FBA5..0x41FBB1) with the timer 0x52AD64
    // at 0x82; back to 0 once all five bones (0x830D4C) are brought
    // (0x41FC10). In 2, each run takes one from the timer while the byte
    // 0x52F1CB is set (0x41FC1D..0x41FC26); FrameTimers sets it once every
    // 0x40 ticks (0x4A2AEC..0x4A2B0E). Below 0x64 the mission goes back to 0
    // (0x41FC37..0x41FC40).
    {0x12, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The balance's throw (0x41EAA9..0x41EB0F): while kPlayerWord38E is not 0,
// object 3 is stood on and not touched (ObjectFlags & 3 == 2, the call at
// 0x41EAB8) and its end is below -0x3000 (0x4885A0, 0x41EAC7..0x41EAD3), the
// player in kPlayer is thrown up (0x434090 at 0x41EAFE, sound 0x1C at
// kPlayer). The fan's switch (0x41EB2C..0x41EB7A): object 4 stood on and not
// touched (the call at 0x41EB48), down, and kPlayerWord64C not 0 turn the fan
// on (0x52F938 |= 1). Both test what the player in kPlayer stands on.
inline constexpr Code      kStandTestCall[] = {
    {0x0041EAB7, 2, {0x57, 0xE8}},  // push edi (3); call ObjectFlags
    {0x0041EB46, 3, {0x6A, 0x04, 0xE8}},  // push 4; call ObjectFlags
};
inline constexpr uintptr_t kStandTestCalls[] = {0x0041EAB8, 0x0041EB48};

// The fan: while 0x52F938 & 1 (0x41EBE1), each run of the script plays sound
// 0xA3 at node 0xA (`push 0xA3; call StartSound`, the call at kFanSoundCallAt,
// 0x41EC24..0x41EC33) and speeds the fan up by kFrameTicks (0x41EBEE..0x41EC0C).
inline constexpr Code      kFanSoundCall     = {0x0041EC2E, 6, {0x68, 0xA3, 0x00, 0x00, 0x00, 0xE8}};
inline constexpr uintptr_t kFanSoundCallAt   = 0x0041EC33;

// The boss's phase, int 0x52F8E8. In 0 the first run whose kPlayerWord38E is
// set in kCameraArea 2 sets 1 and starts the boss's talk (StartTalk at
// kBossTalkCallAt); in 1 the first run whose kTalkTimer reads 0 (operand
// kBossTalkTimerRead) sets 2 and the fight starts (0x41F828..0x41F85F).
// kBossStart is the script's first instruction.
inline constexpr Code      kBossStart        = {0x0041E880, 5, {0xA1, 0xE8, 0xC5, 0x53, 0x00}};  // mov eax, [0x53C5E8]
inline constexpr Code      kBossTalkCall     = {0x0041F80C, 11, {0xC7, 0x05, 0xE8, 0xF8, 0x52, 0x00, 0x01, 0x00, 0x00, 0x00, 0xE8}};  // mov [0x52F8E8], 1; call
inline constexpr uintptr_t kBossTalkCallAt   = 0x0041F816;
inline constexpr uintptr_t kBossTalkTimerRead = 0x0041F82A;

// The boss (creature callback kBossUpdate, set at 0x406F3F; phase 0x52F8E8)
// shows its bar only while kCameraArea is kBossArea (0x41DE7D..0x41DEB3);
// its fight's place (inferred: its update has no other test of the player).
inline constexpr uintptr_t kBossUpdate       = 0x0041DDB0;
inline constexpr int32_t   kBossArea         = 2;

}  // namespace ts2::game::addr::level5
