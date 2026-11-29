#pragma once
// The frame's render, the renderer (nu3d, Direct3D 6) and the 2D sprites.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

// The frame's render.
inline constexpr uintptr_t kRenderOff        = 0x00559C5C;  // int, RenderFrame returns at once when non-zero
// Return addresses of the RenderFrame calls of the level's frames.
inline constexpr uintptr_t kRenderFromLevelFrame       = 0x0049E322;
inline constexpr uintptr_t kRenderFromLevelFramePaused = 0x0049E5FC;
// Return address of LevelFrame's ParticlesUpdate call, which follows its
// player functions.
inline constexpr uintptr_t kParticlesFromLevelFrame = 0x0049E1AE;
// Return address of LevelFrame's HudBuild call.
inline constexpr uintptr_t kHudFromLevelFrame = 0x0049E311;
// `push 1; call FrameLimit` in RenderFrame. ToyStory2Fix points the call at
// its own limiter, so only the opcodes are expected.
inline constexpr Code      kRenderFrameLimitCall = {0x00441909, 3, {0x6A, 0x01, 0xE8}};
inline constexpr uintptr_t kRenderFrameLimitCallAt = 0x0044190B;  // the call

// The level's background picture scrolls with the camera's yaw: RenderFrame's
// BackdropUpdate (0x48F230, called at 0x441252) adds the turn since the yaw
// it kept (int kBackdropYaw, the turn wrapped to half a turn either way,
// 0x48F2D3..0x48F302) to the scroll (float kBackdropScroll), which it keeps
// within the picture's width (0x48F32F..0x48F38F); DrawBackdrop draws the
// picture from it.
inline constexpr uintptr_t kBackdropYaw      = 0x00830C4C;
inline constexpr uintptr_t kBackdropScroll   = 0x00830C50;

// The renderer.
inline constexpr uintptr_t kDevice           = 0x00884008;  // game::Device*
inline constexpr uintptr_t kViewport         = 0x00884680;  // game::ViewportDesc applied by BeginScene
inline constexpr uintptr_t kClipHeight       = 0x00884634;  // int bottom of the clip rectangle
inline constexpr uintptr_t kClipWidth        = 0x00884638;  // int right of the clip rectangle

// The rain's streaks: a table of kRainStreaks entries of 16 bytes at the
// pointer kRainTable (made by 0x44ED60 at a rainy level's start, which marks
// each free, +0xC 0; 0x41A8B0, 0x41E394, 0x42E77C). Rain (0x44ED90), called by
// the level scripts at kRainCalls, moves each streak by kFrameTicks
// (0x44EDC4..0x44EE1B) and makes new ones as kRainSpawn grows by kFrameTicks
// (0x44EE1D..0x44EE42), each in front of the view camera SetViewCamera last
// had (0x555314..0x55531C, 0x44EEC3..0x44EF5D). RenderFrame draws the table
// in each view (0x44F010).
inline constexpr uintptr_t kRainTable        = 0x0054F08C;  // pointer, 0 before a rainy level
inline constexpr size_t    kRainTableSize    = 0x400;
inline constexpr uintptr_t kRainSpawn        = 0x00557708;  // int
inline constexpr Code      kRainCall[] = {
    {0x0041B5C2, 1, {0xE8}},
    {0x0041FD3C, 1, {0xE8}},
    {0x0042EEE2, 1, {0xE8}},
};
inline constexpr uintptr_t kRainCalls[] = {0x0041B5C2, 0x0041FD3C, 0x0042EEE2};

// The HUD and 2D.
// The queued 2D sprites: a linked list (next pointer first) of nodes taken
// from a pool of kSpritePoolSize, drawn and emptied by RenderFrame.
inline constexpr uintptr_t kSpriteList       = 0x00884AC0;  // head node, 0 when empty
inline constexpr uintptr_t kSpriteFree       = 0x005086FC;  // int nodes left in the pool
inline constexpr int       kSpritePoolSize   = 2000;

// Lists RenderFrame draws and empties besides the sprites.
// The beams (laser): kBeamCount entries filled downwards (0x44E100, which
// drops a beam when the list is full); drawn from this index up to
// kBeamCount, which is then stored here (0x441855).
inline constexpr uintptr_t kBeamFirst        = 0x004F72D4;  // int
inline constexpr int       kBeamCount        = 100;
// The flares, at most kFlareMax a frame (0x44F208), drawn and cleared by
// 0x44F190.
inline constexpr uintptr_t kFlareCount       = 0x00559C64;  // int
inline constexpr int       kFlareMax         = 8;
inline constexpr uintptr_t kFlareLength      = 0x0054DD50;  // int
inline constexpr uintptr_t kFlareFlag        = 0x0054E050;  // int16

}  // namespace ts2::game::addr
