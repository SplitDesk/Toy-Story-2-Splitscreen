#pragma once
// The level loop's state: why it ends, the fade timer, lives, saved progress
// and the restart point.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

// int16 why the level loop ends: 0 running, 1 a token ended the level
// (0x4A188F, 0x49FF85), kExitDied the player died (PlayerHurt: a fall
// 0x407302, health below 0 0x4073E2), 5 exit level (0x49F929). The loop ends
// once it is set and kFadeTimer is 0 (0x49DC4B). After kExitDied it restarts
// the player while kPlayerLives is not 0 (PlayerRestart 0x49DCB3, then the
// loop's start again, 0x49DBD6), otherwise the game is over (0x49DCD0);
// kDeathBranch reads kExitState first (0x49DC87).
inline constexpr uintptr_t kExitState        = 0x0052B7DC;
inline constexpr int16_t   kExitDied         = 2;
inline constexpr Code      kDeathBranch      = {0x0049DC87, 6, {0x66, 0xA1, 0xDC, 0xB7, 0x52, 0x00}};
// int16, counted down by kFrameTicks to 0 by FrameTimers (0x4A2BBE). While
// kExitState is set, passing below kFadeBlackTicks fades the screen to black:
// the writes of FadeTo(0, 0, 0, kFadeLevelSpeed) (0x4A2BD4..0x4A2C06). The death
// sets 0x78 (0x4073EA) or kFadeBlackTicks (0x40730B); the level loop's start
// sets kFadeStartTicks (0x49DC3A) with FadeTo(kFadeNormal x3, kFadeLevelSpeed)
// (0x49DBDB..0x49DC43, returning to kLevelLoopFadeIn).
inline constexpr uintptr_t kFadeTimer        = 0x0052F2DC;
inline constexpr int16_t   kFadeBlackTicks   = 0x2E;
inline constexpr int16_t   kFadeStartTicks   = 0x5A;
inline constexpr int       kFadeNormal       = 0x80;
inline constexpr int       kFadeLevelSpeed   = 6;
inline constexpr uintptr_t kLevelLoopFadeIn  = 0x0049DC48;
// int16 lives: PlayerRestart takes one (0x414155).
inline constexpr uintptr_t kPlayerLives      = 0x0052F39A;
// The progress kept between levels and in the save: SaveProgress writes
// kPlayerLives (a byte at +0x138) and health (+0x144) into it; the level
// loop's two paths between levels call it (0x453F74, 0x454093), and
// LoadProgress (0x4A2CC0) reads them back at each level's start (0x49DB97).
inline constexpr uintptr_t kProgress         = 0x0052EF90;
// Where PlayerRestart puts Buzz (0x41411E..0x41417C): x, y, z and the angle;
// PlayerStep4A28F0 sets it as he passes a restart point (0x4A2942..0x4A295A).
// LevelStart sets it to the level's start point: PlayerInit 0x433D50 (called at
// 0x414944) puts Buzz at the start in the table 0x4F59A4 and copies it here
// (0x433DA2..0x433DE3).
inline constexpr uintptr_t kRestartPoint     = 0x0052F34C;
inline constexpr size_t    kRestartPointSize = 0x10;
// Shared variables PlayerRestart clears besides the particle pool
// (ClearParticles, 0x41421C): 0x52F120 (0x414238) and 0x52AD80 (0x414232),
// both read by StartSound (0x49E683, 0x49E671); the shake 0x52EF44 and
// 0x52F2DA (0x41423A..0x414248). It also clears kPlayerSurfaceNext
// (0x41420F), which is the player's own.
inline constexpr Block     kRestartShared[] = {
    {0x0052F120, 0xA0}, {0x0052AD80, 0x4}, {0x0052EF44, 0x4}, {0x0052F2DA, 0x2},
};

}  // namespace ts2::game::addr
