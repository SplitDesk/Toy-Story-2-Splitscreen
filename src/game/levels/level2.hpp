#pragma once
// Level 2's script (the level's part of 0x418720).

#include "game/addresses/general.hpp"
#include "game/addresses/player.hpp"
#include "game/addresses/world.hpp"

namespace ts2::game::addr::level2 {

// Its only area test found is at 0x41A591 (area 1, the water); its area
// sections are not mapped.

inline constexpr OwnedEvent kOwnedEvents[] = {
    // The RC car's race, in the code every run runs: its talk (0x41925B,
    // creature 0x1D) sets 0x52F2F8 to 1, then 2 (0x4192BF), 3 once won
    // (0x4194B4). Each run counts laps from kPlayer (0x4192E0..0x419366) and
    // cancels it while 0x52F2F8 is not 0 and kPlayer is out of the garden
    // with the car out of view (0x4194C2..0x419516).
    {0x1D, 0x0052F2F8, 1, 2, kNoArea, {0, 0, {}}},
};

// The mound smoke: once a tick (0x4196A6..0x41977C) the script goes through
// the mound points (a list at the pointer kMoundPoints: a uint16 count, then
// 12-byte entries of x, y and z in units of 32, 0x419635..0x419670; it takes
// those whose y equals ebx, 0x4196B5) and makes smoke (kind 3, 0x41971C) at
// each point the game camera is near: it reads kCamera's y, x and z through
// the operands kMoundCameraY, X and Z (0x4196C2, 0x4196CB, 0x4196DD) and
// measures them from the point at y kMoundSmokeY (0x4196D4, 0x419716).
// kMoundPointTest is the loop's start, with the entry's index times 3 in esi
// and the list in ecx.
inline constexpr uintptr_t kMoundPoints      = 0x00559C78;
inline constexpr Code      kMoundPointTest   = {0x004196B2, 7, {0x8D, 0x34, 0x7F, 0x39, 0x5C, 0xB1, 0x08}};
inline constexpr uintptr_t kMoundCameraY     = 0x004196C4;
inline constexpr uintptr_t kMoundCameraX     = 0x004196CC;
inline constexpr uintptr_t kMoundCameraZ     = 0x004196DF;
inline constexpr int32_t   kMoundSmokeY      = -0xBB0;

// The pump that fills the duck. Each run the script counts the press wait
// 0x52F658 down by kFrameTicks (0x419A98..0x419AAE, stored at kPumpWaitStore)
// and tests whether the player is on the pump: kPumpStand is kPumpStandValue
// (0x419AB2; see kPlayerSurface) and the
// int16 kPumpStandWord is not 0 (0x419ABB); the meaning of either beyond
// this test is not checked. When he is not, the pump is released: kPumpTarget
// 0 (0x419B08). When he is, with no wait and kPumpTarget 0 (0x419AC4,
// 0x419ACC), it is pressed: sound 0x38 at kPlayer (0x419AE4), wait 0x1E and
// kPumpTarget kPumpPressed (0x419AF2, 0x419AFC). The plunger 0x52F674 follows
// kPumpTarget by kFrameTicks (0x419D90..0x419DB3); while it is above it by
// more than 0x80 the pump pumps (0x52F60C, 0x419D99), and the next run fills
// the duck 0x52F6B4 by 48 a tick while the player's kPumpRate is below 0,
// else 32 (0x419B1E..0x419B3C), up to 0x1000; with no pumping it empties by
// 10 a tick down to 0x400 (0x419B7E..0x419BA6).
// kPumpStandTest, kPumpStandWordTest, kPumpTargetTest and kPumpRateTest are
// the operands of those reads (0x419AB2, 0x419ABB, 0x419ACC, 0x419B26).
inline constexpr Code      kPumpWaitStore    = {0x00419A9F, 5, {0xA3, 0x58, 0xF6, 0x52, 0x00}};  // mov [0x52F658], eax
inline constexpr uintptr_t kPumpStand        = kPlayerSurface;
inline constexpr int32_t   kPumpStandValue   = 0xB;
inline constexpr uintptr_t kPumpStandWord    = 0x0052F39C;
inline constexpr uintptr_t kPumpTarget       = 0x0052F690;
inline constexpr int32_t   kPumpPressed      = 0xC00;
inline constexpr uintptr_t kPumpRate         = kPlayerWord64C;
inline constexpr uintptr_t kPumpStandTest    = 0x00419AB4;
inline constexpr uintptr_t kPumpStandWordTest = 0x00419ABE;
inline constexpr uintptr_t kPumpTargetTest   = 0x00419ACE;
inline constexpr uintptr_t kPumpRateTest     = 0x00419B28;

// The spring that throws the player up (0x419FB6..0x41A1EF, entered only at
// kSpringStart and left only at kSpringEnd). The script keeps the player's
// kPumpStand when it is 8..0xB, 0x52F38E is not 0 and kPumpRate is not 0
// (0x419119..0x419138). With it 0xA, kSpringCount 0 and 0x52F610 not 0 (set
// at 0x419FF0 once 0x52F6C8 and 0x52F6CC both go down, 0x419F05), the count
// starts at 2 (0x419FDC); while above 0 it grows by the ticks in ebp
// (0x41A12B), and as it passes 6 the player in kPlayer is thrown up: sound
// 0x1C at kPlayer (0x41A169), 0x434090(-0x1080, 2) (0x41A175), kPlayerFlags
// |= 0x44 (0x41A18B). Past 0x20 it goes to -0x20 (0x41A137) and back up to
// 0 by the ticks (0x41A1BC..0x41A1C9). ebp holds kFrameTicks here (loaded at
// 0x419F80, 0x419FAD, 0x41A1E7) and after it (0x41A210).
inline constexpr Code      kSpringStart      = {0x00419FB6, 7, {0x8B, 0x44, 0x24, 0x10, 0x83, 0xF8, 0x0A}};
inline constexpr Code      kSpringEnd        = {0x0041A1F0, 6, {0x8B, 0x0D, 0xE4, 0xF5, 0x52, 0x00}};
inline constexpr uintptr_t kSpringCount      = 0x0052F66C;
// The throw's first instructions: `push 1; push 2; mov [kPlayerWord64C], ebx`
// (0x41A153, reached only by falling through from 0x41A151).
inline constexpr Code      kSpringThrow      = {0x0041A153, 10, {0x6A, 0x01, 0x6A, 0x02, 0x89, 0x1D, 0x4C, 0xC6, 0x53, 0x00}};
// The count the throw happens past (0x41A141..0x41A151).
inline constexpr int32_t   kSpringThrowCount = 6;
// kPlayerSurface on the car's top where the spring is: the test log of
// 2026-11-23 shows it for both players across that whole part, x 378331..
// 460807, z -472500..-426352, y -46626..-67894, and -1 whenever a player is
// in the air.
inline constexpr int32_t   kSpringSurface    = 0xA;

// The board that the player pushes over (0x41A1F0..0x41A2EC, entered only
// from the spring's end, kSpringEnd, and left only at kBoardEnd). While
// 0x52F5E4 is not 0x80000000 and the board's angle 0x52F5F0 is at least
// 0x299, it turns by 8 a tick, halved, while the player in kPlayer pushes the
// level's first pushable block (kPushing kBoardPushing, 0x41A214..0x41A239),
// and by nothing otherwise; below 0x299 it falls by itself (0x41A210). As it
// passes 0x299 the script calls 0x4878D0(2), 0x4878D0(3) and 0x4878A0(4)
// and ends the push (kPushing 0, 0x41A275). The angle turns node 5 (0x41A2D0)
// and node 0xB (0x41A2DF). ebp holds kFrameTicks there (0x41A210, 0x41A229),
// and is loaded again at 0x41A2E4.
inline constexpr Code      kBoardEnd         = {0x0041A2ED, 5, {0xA1, 0xEC, 0xF5, 0x52, 0x00}};
inline constexpr int32_t   kBoardPushing     = 1;

// The second board, which falls once the level's second pushable block moves
// (0x41A2ED..0x41A3E6, reached only from kBoardEnd). While kSecondBoardState
// is 0: with kPlayer's y not below kSecondBoardY (0x41A2F6) the block's
// progress along its path, kSecondBoardBlock (int16 at +0x18 of the entry,
// which PushUpdate moves by kFrameTicks while it is pushed, 0x433ADE), is set
// to 0 (0x41A347); with it below and the progress not 0 (0x41A302), the board
// falls: kSecondBoardState 1, 0x4878D0(0xB), 0x4878A0(0xC), 0x52F368 and
// 0x52F370 0 and kPushing 0 (0x41A30F..0x41A33C). kSecondBoardYTest and
// kSecondBoardBlockTest are the operands of those two reads.
inline constexpr uintptr_t kSecondBoardState = 0x0052F5EC;
inline constexpr int32_t   kSecondBoardY     = static_cast<int32_t>(0xFFFEFD07);
inline constexpr uintptr_t kSecondBoardBlock = kPushables + 1 * kPushableSize + 0x18;
inline constexpr uintptr_t kSecondBoardYTest = 0x0041A2F8;
inline constexpr uintptr_t kSecondBoardBlockTest = 0x0041A305;

// The boss (creature callback kBossUpdate, set at 0x406E7C; phase 0x52F664,
// counted to its token by the script, 0x41A4EB..0x41A554). In phase 2 it
// fights kPlayer while his y is at most kBossZoneTop: its bar, its shots and
// its moves to him (0x418AEB..0x418B5C); above it, it goes back to its home
// (+0x5C, +0x64 from +0x50, +0x58) and bolts pass through it (def flags 4)
// (0x418A87..0x418ABE).
inline constexpr uintptr_t kBossUpdate       = 0x004189C0;
inline constexpr int32_t   kBossZoneTop      = static_cast<int32_t>(0xFFF8E000);

}  // namespace ts2::game::addr::level2
