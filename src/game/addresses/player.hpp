#pragma once
// Buzz: his object, the variables kept per player, his particles' handles and
// his screen fade.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

// Buzz is one static object addressed as globals.
inline constexpr uintptr_t kPlayer           = 0x0052F300;  // game::Player
inline constexpr uintptr_t kPlayerFlags      = 0x0052F340;  // uint16; bit 2 holds the player's actions (0x49E108)
inline constexpr uintptr_t kPlayerWord34A    = 0x0052F34A;  // int16 cleared by LevelFrame before PlayerPostUpdate (0x49E18E)
// int, in kPlayerState. PlayerUpdate's 0x434550 sets it from the collision
// (0x487AB0, 0x4345AF..0x4345B7) or, when kPlayerSurfaceNext is not -1, to
// that (0x434599..0x4345D0), then sets kPlayerSurfaceNext to -1 (0x4345D7);
// at 0 to 3 it hurts the player (PlayerHurt(0, 2) at 0x4346B2, while +0x94
// and +0x98 of the player object are 0). PlayerStep4100F0 copies
// kPlayerSurfaceNext into it unless that is -1 (0x410395..0x4103A3).
// PlayerRestart (0x41420A) and PlayerInit (0x433E5E) write it too. Level 2's
// script tests it for 8, 9 (0x419DCC, 0x419E22), 0xA (the spring) and 0xB (the
// pump). [inferred] what the player stands on.
inline constexpr uintptr_t kPlayerSurface    = 0x0052B81C;
// int, in kPlayerState: PlayerStep4100F0 sets it to a touched particle's byte
// at +4, halved, less 0x5A, while 0x52F38E is not 0 (0x410238..0x41024B; the
// level 2 puddles); PlayerUpdate takes it into kPlayerSurface and clears it
// (above). Only the player's code reads or writes it (0x41024B, 0x410395,
// 0x41420F, 0x433E64, 0x434599, 0x4345D7).
inline constexpr uintptr_t kPlayerSurfaceNext = 0x005281A4;
// Two values in kPlayerState that level 2's script tests with
// kPlayerSurface before its X and tyres (0x419119..0x419138: both not 0);
// their meaning is not checked. int16 kPlayerWord38E is 0 while
// PlayerStep4100F0 leaves 0x5281A4 alone (0x410238); the spring sets int
// kPlayerWord64C to 0 when it throws (0x41A157), and the pump fills faster
// while it is below 0 (0x419B26).
inline constexpr uintptr_t kPlayerWord38E    = 0x0052F38E;
inline constexpr uintptr_t kPlayerWord64C    = 0x0053C64C;
inline constexpr uintptr_t kPlayerHealth     = 0x0052F396;  // int16, 14 when full, below 0 when dead
// int16 coins, raised by one up to 99 by a coin pickup (0x41020C, 0x4A1641)
// with a sound at 50 (0x410219, 0x4A164F); the coin talks compare it with 50
// (0x49FDEA, 0x4A1DB3). Shared by the players: left out of kPlayerState.
inline constexpr uintptr_t kCoins            = 0x0052F39E;
// While bit kPlayerHeld of kPlayerFlags is set, LevelFrame keeps only the
// actions kHeldActions (0x49E108, 0x49E124); it does the same while the level
// starts, kExitState 0 and kFadeTimer above kFadeHoldTicks (0x49E111).
inline constexpr uint8_t   kPlayerHeld       = 0x04;
inline constexpr uint16_t  kHeldActions      = 0x0309;
inline constexpr int16_t   kFadeHoldTicks    = 0x3C;

// The game variables of one Buzz, written by the player's functions in the
// write trace of 2026-11-15 (8602 frames) and kept per player. The extents
// are [inferred]: each covers the ranges the trace saw written in one module.
struct Block {
    uintptr_t at;
    size_t size;
};
// int the area Buzz (kPlayer) is in, numbered as kCameraArea: RenderFrame
// sets it to the camera's area (0x440FED), then to kPlayer's (0x4402B0:
// 0x43FEF0 from the area it held, or 0x4885C0 with kPlayer); PlayerUpdate's
// 0x435F30 sets it too (0x4360F8, through 0x440260 and 0x43FEF0). Level
// scripts and creature updates test it (level 8's boss: 0x424279, 0x422690,
// 0x4228AD). Kept per player.
inline constexpr uintptr_t kPlayerArea       = 0x005D2A8C;
// byte[] the grapple targets on screen: RenderFrame (0x440F70) writes the
// index of each target of the level's list (0x559D5C) its view shows
// (0x441696..0x441734) and 0xFF after them (0x441849); the first-person aim
// (0x4038E0) adds them to its targets while 0x882938 is not 0
// (0x403A30..0x403A64). The extent up to 0x5D2AB8, the next address the exe
// uses, is [inferred]. Kept per player: each view is drawn in its player's
// context.
inline constexpr uintptr_t kGrappleTargets   = 0x005D2A94;

inline constexpr Block kPlayerState[] = {
    {0x0050A098, 0x4AC},   // hand and head positions (0x4011D0), camera and aim state (0x402A10, 0x405860)
    {0x0052AD88, 0x2},     // kPadActions
    {0x0052AD98, 0x4},     // camera (0x4045E0, 0x403450)
    {0x0052ADC0, 0x14},    // kCamera
    {0x0052B7E8, 0x30},    // camera path (0x402A10, 0x405860, 0x403450)
    {0x0052B81C, 0x4},     // kPlayerSurface
    {0x005281A4, 0x4},     // kPlayerSurfaceNext
    {0x0052C824, 0x18},    // HUD timers (0x49FD40)
    {0x0052F2E0, 0x10},    // HUD slide positions (0x49FD40)
    {0x0052F2FE, 0xA0},    // kPadActionsPrev, kPlayer, restart point, health, lives
    {0x0052F3A0, 0x34},    // camera target; kCoins before it is shared
    {0x0053C5D0, 0x8C},    // movement and action state (0x436220, 0x433ED0), kPushing
    {0x0053C660, 0x20},    // movement and action state, the push sound timer (0x433712)
    {0x0053C810, 0x50},    // movement and action state
    {0x0053E4B8, 0x1298},  // PlayerPostUpdate's effect lists (0x43BA80)
    {0x00728698, 0x88},    // collision code variables before kCollisionObjects
    {0x00728DA0, 0x808},   // collision code variables between the two arrays
    {0x0072D298, 0x1C},    // collision code variables after kCollisionInstances
    {0x00731CD8, 0x8},     // kStickX, kStickY
    {0x00830C9C, 0x8},     // written by PlayerStep49FB40 and HudBuild
    {0x00830D30, 0x4},     // Buzz's Y last frame, for the water splash (0x4A33B7, 0x4A367E)
    {0x00830C94, 0x4},     // kEventChoice
    {0x00830CC4, 0x4},     // kEventState
    {0x00830D28, 0x4},     // written by PlayerStep4A0F80 in event states 3 and 4 (0x4A196A, 0x4A19F8)
    {0x00830E2C, 0x4},     // kGlowParticle
    {0x00882794, 0x2},     // kPadPrev
    {0x0088279C, 0x2},     // kPadNow
    {0x00882920, 0x100},   // carried and power-up state (0x4A48B0..0x4A5D30), kLaserBolts
    {0x00559E80, 0x4},     // kHangObject
    {0x0054DE9C, 0x2},     // kScreenColour: the screen fade's current colour, the
    {0x00554038, 0x2},     //   water depth and the fade's target and speed
    {0x0054DD6C, 0x2},
    {0x00557A9C, 0x2},
    {0x0052ADB8, 0x1},
    {0x0052AD8C, 0x1},
    {0x0052C820, 0x1},
    {0x00529E50, 0x1},
    {0x005D2A8C, 0x4},     // kPlayerArea
    {0x005D2A94, 0x24},    // kGrappleTargets
};

// Pointers into the shared particle pool a new player's state must not share
// with player 1, and the value each has when it points nowhere.
struct Handle {
    uintptr_t at;
    uint32_t none;
};
inline constexpr uintptr_t kGlowParticle     = 0x00830E2C;
// int x, y, z: where Buzz's laser starts, written by PlayerPostUpdate each
// frame. In first person (kCameraMode not 0) it is the first-person arm's
// point (0x5000, 0x1500, -0x3800) from node 0x2F, plus kPlayer with y less
// 0x3000 (0x4018BC..0x401922); otherwise kHandOffset from bone kHandBone of
// kPlayer (ModelPoint, 0x401929..0x401953). The glow is put there each frame
// (0x4A2E11..0x4A2E38) and the laser's shots are made there (ParticleAdd,
// kinds 0x47 and 0x48, kShotCallsAt).
inline constexpr uintptr_t kHand             = 0x0050A0A0;
inline constexpr int32_t   kHandOffset[]     = {-0x85, -0xD3, -6};
inline constexpr int       kHandBone         = 0xF;
// Where both ways of placing kHand join: mov esi, [0x52F378].
inline constexpr Code      kHandPlaced       = {0x0040195B, 6, {0x8B, 0x35, 0x78, 0xF3, 0x52, 0x00}};
// The laser's two shots, at a target (0x4A4A70) and straight on
// (0x4A4B34): push eax / push ecx, then the call.
inline constexpr Code      kShotCall[]       = {
    {0x004A4A6F, 2, {0x50, 0xE8}},
    {0x004A4B33, 2, {0x51, 0xE8}},
};
inline constexpr uintptr_t kShotCallsAt[]    = {0x004A4A70, 0x004A4B34};
// PlayerPostUpdate picks Buzz's animation (int16 0x52F390). On the ground
// and slower than 0x200 (0x52F374, 0x52F378), a direction held (kPadActions
// & 0xF0, the test at 0x401243) gives the moving animation (0, 0x4014CC)
// unless 0x53C664 is 0x1E; with none held, the standing ones (0x401259..).
// In first person the directions turn Buzz and he does not move, so seen
// from outside he stood in the moving animation (the user's test). kMoveTest
// is the test's operand; kMoveTestBefore (mov eax, [0x52F378]) is on the
// only path to it.
inline constexpr uintptr_t kMoveTest         = 0x00401245;
inline constexpr Code      kMoveTestBefore   = {0x0040122E, 5, {0xA1, 0x78, 0xF3, 0x52, 0x00}};
inline constexpr uint8_t   kMoveDirections   = 0xF0;
// The first-person aim markers, particles: the square (0x403BD3) and the
// marker (0x4041F6). The game ends them with a life of 1 and no handle
// (0x402104..0x402127), and the glow with a life and sprite of 0 and no handle
// (0x4A2EC6..0x4A2EDE).
inline constexpr uintptr_t kAimMarkers[]     = {0x0050A4DC, 0x0050A538};
inline constexpr Handle kPlayerHandles[] = {
    {kGlowParticle, 0xFFFFFFFF},  // glow (0x4A2DDC)
    {0x0050A4DC, 0xFFFFFFFF},     // aim marker (0x40211A)
    {0x0050A538, 0xFFFFFFFF},     // aim marker (0x402104)
    {0x00882934, 0},              // carried object (0x4A5070)
    {0x0053C648, 0},              // kPushing
    {0x00559E80, 0xFFFFFFFF},     // kHangObject
    {0x00882994, 0},              // kLaserBolts: bolt 1 inactive (kBoltActive)
    {0x008829C0, 0},              // bolt 2
    {0x008829EC, 0},              // bolt 3
    {0x00882A18, 0},              // bolt 4
};
// The player's laser bolts: kBoltCount entries of kBoltSize bytes. Each
// frame PlayerStep4A62A0 (0x4A6362) runs 0x4A5C40, which draws each active
// bolt as a beam (0x4A5CCE) and moves it by its velocity and kFrameTicks
// (0x4A5CF9..0x4A5D1B); 0x4A5D30 walks the same entries (0x4A5D38..0x4A5D5F).
inline constexpr uintptr_t kLaserBolts       = 0x00882970;
inline constexpr int       kBoltCount        = 4;
inline constexpr uint32_t  kBoltSize         = 0x2C;
inline constexpr uint32_t  kBoltActive       = 0x24;        // int16 ticks of flight left, inactive at 0 (0x4A5C53)
// int, in kPlayerState: the player's laser shots left. 6 at a level's start
// (0x4A48F6); each PlayerUpdate (0x4A4910 from 0x436220) sets it to 6 and,
// while 0x882964 is not 0, takes one for each particle of kind 0x47 or 0x48
// with life left (0x4A4924..0x4A4951); firing takes one (0x4A4B48..0x4A4B58).
// Levels read it as 6 for no bolt in flight and then give their targets the
// creature def flags 4, which a bolt particle passes through (0x411C6A).
inline constexpr uintptr_t kShotsLeft        = 0x00882968;
inline constexpr int32_t   kShotsFull        = 6;
// int movable collision object the player hangs from, -1 when none: set in
// PlayerUpdate (0x43611D, 0x43620C), read by his collision pass (0x488F13)
// and by the levels' code (0x41C765, 0x41E8C7, 0x49EC00).
inline constexpr uintptr_t kHangObject       = 0x00559E80;

// The screen fade's state. DrawScreenFade lays the current colour over the
// screen (int16 red, green, blue, none while all are 0x80). FadeTo sets the
// target (uint8 each) and the speed (uint8) and resets the water depth;
// FadeStep moves the current colour toward the target by speed and
// kFrameTicks (0x4A1BE0..). PlayerStep4A2D80 sets the current colour to the
// water's while the player's camera is below the water surface (0x4A32EC,
// int16 depth at kWaterDepth) and to 1 when it comes out (0x4A335C, ebp = 1
// from 0x4A2D90).
inline constexpr uintptr_t kScreenColour[] = {0x0054DE9C, 0x00554038, 0x0054DD6C};
inline constexpr uintptr_t kWaterDepth       = 0x00557A9C;  // int16, -1 when not under water
inline constexpr uintptr_t kFadeTarget[]     = {0x0052ADB8, 0x0052AD8C, 0x0052C820};
inline constexpr uintptr_t kFadeSpeed        = 0x00529E50;
// Return addresses of CameraUpdate's FadeTo calls, the fades of one player's
// camera (0x4058A1, 0x4058BE, 0x4058F9, 0x405926).
inline constexpr uintptr_t kCameraFades[]    = {0x004058A6, 0x004058C3, 0x004058FE, 0x0040592B};

}  // namespace ts2::game::addr
