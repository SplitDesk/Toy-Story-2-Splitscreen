#pragma once
// The game's functions the mod hooks or calls.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

namespace fn {
// Functions the mod hooks are hook::Code with their first instructions.
inline constexpr Code PollInput = {0x00414AF0, 5, {0xA1, 0x3C, 0x9D, 0x52, 0x00}};  // void ()
inline constexpr uintptr_t MapPadActions  = 0x0049EBA0;  // void (): kPadNow to kPadActions
// LevelFrame's player functions, in its order (0x49E132..0x49E1A4).
// void (): the cutscene paths (the talks' and the events'), which move Buzz
// and the camera, and the talk text box (0x401C30, called at 0x402AB1).
inline constexpr Code PathControl = {0x00402A10, 5, {0xA1, 0xF4, 0xA1, 0x50, 0x00}};
inline constexpr Code PlayerUpdate = {0x00436220, 5, {0x83, 0xEC, 0x1C, 0x53, 0x55}};  // void (game::Player*)
inline constexpr uintptr_t CameraUpdate   = 0x00405860;  // void ()
inline constexpr Code PlayerStep4A28F0 = {0x004A28F0, 7, {0x80, 0x25, 0x40, 0xF3, 0x52, 0x00, 0xF7}};  // void (): restart point
inline constexpr Code PlayerStep4A0F80 = {0x004A0F80, 5, {0xA0, 0xC9, 0xF1, 0x52, 0x00}};  // void (): health, lives, tokens
inline constexpr Code PlayerStep4A62A0 = {0x004A62A0, 5, {0xA1, 0xE0, 0xC5, 0x53, 0x00}};  // void ()
// void (): the player touches the particles near him (kParticleTouch): picks
// up the pickups that are particles, and is hurt by the harmful ones
// (PlayerHurt, 0x41038D).
inline constexpr Code PlayerStep4100F0 = {0x004100F0, 9, {0x83, 0xEC, 0x1C, 0x8B, 0x0D, 0x04, 0xF3, 0x52, 0x00}};
// void (): for each creature in kCreatures that the player touches and that
// has bit 0x80 of kCreatureFlags (0x407637): sets kCreatureTalk (0x40765F),
// hits it (CreatureHit, 0x4076BB) and knocks the player back (PlayerHurt,
// 0x4076C8).
inline constexpr Code PlayerCollideCreatures = {0x00407440, 8, {0x83, 0xEC, 0x20, 0xA1, 0x50, 0xC6, 0x53, 0x00}};
// void (int level): the level's script, by level (0x4A1B0A); LevelFrame calls
// it with kLevel after PlayerCollideCreatures (0x49E181). It tests and moves
// the player in kPlayer (level 1: 0x4177D1 makes the crib's locks hittable
// while he is inside) and advances its timers by kFrameTicks.
// int (int object, int node, int angle, int, int min, int max, int speed):
// tilts a level object by where the player stands on it, while he stands on
// it (kObjectStoodOn without kObjectTouched, 0x49EC2E) and does not hang from
// it (0x49EC00); measures him from kPlayer (0x49EC87, 0x49EC90) and returns
// the new angle. Level 1's balance board (0x4183BA). The meaning of the
// fourth and the last three arguments is [inferred] from the call.
inline constexpr Code TiltObject = {0x0049EC00, 5, {0xA1, 0x80, 0x9E, 0x55, 0x00}};
// void (uint8 red, green, blue, speed): starts a screen fade (0x4A1BB0..).
inline constexpr Code FadeTo = {0x004A1BB0, 8, {0x8A, 0x44, 0x24, 0x04, 0x8A, 0x4C, 0x24, 0x08}};
// void (): moves the screen fade's colour toward its target.
inline constexpr uintptr_t FadeStep       = 0x004A1BE0;
// void (): the level's frame timers, the fade to black when the level ends
// (0x4A2BED..0x4A2C06) and FadeStep (0x4A2C0F); LevelFrame calls it once a
// frame (0x49E307).
inline constexpr Code FrameTimers = {0x004A2960, 5, {0xA1, 0xD4, 0xF2, 0x52, 0x00}};
inline constexpr Code LevelScript = {0x004A1B00, 5, {0x8B, 0x44, 0x24, 0x04, 0x48}};
// void (int creature, int path, 4 more): a talk; fills the talk cutscene
// (0x4DF6CC) with the creature (0x402859) and the path (0x4027FF) and starts
// it in PathControl, which moves Buzz (0x402BA9). Called by the level
// scripts and their helpers 0x4A1CE0 (0x4A1E05, 0x4A1E47) and 0x4A1E60
// (0x4A1FE0). The first argument is the creature's record index at those
// helpers (0x4A1D00); at the level scripts' own calls it is [inferred].
inline constexpr Code StartTalk = {0x004027F0, 5, {0x8B, 0x4C, 0x24, 0x10, 0x56}};
// void (): the HUD, the event's text and choice, the talk text and the pause
// menu, all as queued sprites; called by LevelFrame (0x49E30C, returning to
// kHudFromLevelFrame) and by PauseFrame 0x49E330 (0x49E5EB).
inline constexpr Code HudBuild = {0x0049FD40, 6, {0x66, 0xA1, 0x88, 0xAD, 0x52, 0x00}};
// void (): the level loop's frame while kPaused is set: the pause camera,
// HudBuild (0x49E5EB), RenderFrame (0x49E5F7) and PauseMenu (0x49E5FF).
inline constexpr Code PauseFrame = {0x0049E330, 6, {0x66, 0xA1, 0x48, 0x9E, 0x52, 0x00}};
// void (): the pause menu's controls, read from kPadNow and kPadPrev.
inline constexpr uintptr_t PauseMenu      = 0x0049F4B0;
// void (): the level loop's frame while kPaused is clear (0x49DC74). It maps
// kPadNow into kPadActions (0x49E103) and keeps the last three frames' actions
// (0x49E0CF); its render reads the next controls (ReadPad).
inline constexpr Code LevelFrame = {0x0049DFE0, 7, {0x66, 0x8B, 0x15, 0x9C, 0x27, 0x88, 0x00}};
// void (int sound, const void* at): plays a sound, at a position or, with
// null, everywhere (0x49E2BE, 0x4A1948).
inline constexpr uintptr_t StartSound     = 0x0049E660;
// int (sample, int, int, const int* at): starts a sound at a position,
// measured from the listener (0x4A3814..0x4A38E4); StartSound's positioned
// sounds (0x49E82B) and 0x49E9D0 call it.
inline constexpr Code SoundAt = {0x004A3810, 10, {0x8B, 0x44, 0x24, 0x10, 0x8B, 0x15, 0x18, 0x53, 0x55, 0x00}};
// int (int, sample, int, int, const int* at, int): starts a sound at a
// position (null: none, 0x4A3C8A), measured from the listener (0x4A3C90..);
// the creatures' and talks' sounds: 0x49EA60, 0x49EA90, 0x4A1CE0, 0x4A1E60.
inline constexpr Code SoundAtObject = {0x004A3C80, 5, {0x8B, 0x44, 0x24, 0x14, 0x53}};
// void (int track): stops the music (0x436D40) and plays `track` from its
// start (0x413150, which opens it from the audio folder, 0x413184); PauseMenu calls it
// on closing (0x49F610, 0x49F995, 0x49FA57).
inline constexpr Code MusicRestart = {0x0047D880, 5, {0xA1, 0x80, 0x4E, 0x72, 0x00}};
inline constexpr uintptr_t PlayerStep49EEE0 = 0x0049EEE0;  // void (): the player's lighting
inline constexpr Code PlayerPostUpdate = {0x004011D0, 5, {0x83, 0xEC, 0x14, 0x53, 0x55}};  // void ()
inline constexpr Code PlayerStep4A2D80 = {0x004A2D80, 5, {0xA1, 0xE8, 0xC5, 0x53, 0x00}};  // void (): glow
// void (int angle, int flags): hurts the player in kPlayer unless his health
// is below 0 (0x4071EA): flags 1 knocks him back along the angle, 2 takes one
// health and at below 0 sets kExitState kExitDied (0x4073E2), 4 is a fatal
// fall (kExitDied at 0x407302).
inline constexpr Code PlayerHurt = {0x004071E0, 8, {0x66, 0x83, 0x3D, 0x96, 0xF3, 0x52, 0x00, 0x00}};
// void (void* progress): see kProgress.
inline constexpr Code SaveProgress = {0x004A2C80, 10, {0x8B, 0x44, 0x24, 0x04, 0x8A, 0x0D, 0x9A, 0xF3, 0x52, 0x00}};
// void (): empties the particle pool (0x529E58, 0x3C0 dwords); called by
// PlayerRestart (0x41421C) and LevelStart.
inline constexpr Code ClearParticles = {0x0040FAC0, 6, {0x57, 0xB9, 0xC0, 0x03, 0x00, 0x00}};
inline constexpr uintptr_t PlayerStep49FB40 = 0x0049FB40;  // void ()
inline constexpr Code ParticlesUpdate = {0x00410F40, 5, {0x83, 0xEC, 0x10, 0x53, 0x55}};  // void (): the shared particle pool
// void* (int x, int y, int z, int, int kind): makes a particle of a kind
// (table 0x4EC948, 0x40FDFB) at a place through ParticleAdd (0x41007F).
inline constexpr Code SpawnParticle = {0x0040FDF0, 5, {0x8B, 0x44, 0x24, 0x14, 0x53}};
// void* (11 arguments [inferred count]): takes a particle, or returns a dummy
// when the place is far from kCamera.
inline constexpr Code ParticleAdd = {0x0040FAE0, 5, {0x8B, 0x44, 0x24, 0x28, 0x53}};
// void (const game::Camera*): marks each active creature in view or in a
// hidden room, from the room table, the camera's distance and the frustum of
// the last SetViewCamera.
inline constexpr Code CreatureVisibility = {0x00447BD0, 5, {0xA1, 0xD0, 0xF1, 0x52, 0x00}};
// void (creature*): one active creature's update, called by WorldUpdate for
// each (0x40891B). It measures the player from kPlayer (0x407A87, 0x407AF3).
inline constexpr Code CreatureUpdate = {0x004076F0, 5, {0x83, 0xEC, 0x40, 0x53, 0x55}};
// void (creature*, int event): runs a creature's handler for an event by its
// type (0x405D96); WorldUpdate raises 1 (0x40893B) and 2 (0x408A1F),
// CreatureHit raises 1 when it kills (0x408BBE).
inline constexpr Code CreatureEvent = {0x00405D20, 5, {0x51, 0x8A, 0x44, 0x24, 0x0C}};
// void (creature*, int angle, int kind): a hit on a creature by the player
// (0x4076BB), his laser (0x4A5C1D) or a particle (ParticlesUpdate).
inline constexpr Code CreatureHit = {0x00408A60, 5, {0x53, 0x8B, 0x5C, 0x24, 0x10}};
// void (int token, int noCamera): shows one of the level's tokens, once
// (flag at 0x830CD0 + 0x10 * token, 0x4A0DC9): with noCamera 0 it turns the
// camera of the player in kPlayer to the token's node (CameraTo, 0x4A0E16).
// Each normal level shows kBossToken with it once its boss is beaten: the
// level scripts after a count to 0x78 (level 11: 0x42AC5B..0x42AC9B), and
// one creature update in its state 7 (0x416AB0, 0x416D22).
inline constexpr Code ShowToken = {0x004A0DB0, 8, {0x83, 0xEC, 0x10, 0x56, 0x8B, 0x74, 0x24, 0x18}};
inline constexpr int kBossToken = 4;
inline constexpr uintptr_t BuildCreatureBones = 0x004CD880;  // void (void** drawList)
// void (int* point, const void* object, int bone): turns `point`, an offset
// from the object's bone, into a place in the world (PlayerPostUpdate's
// hand, 0x401929..0x401953).
inline constexpr uintptr_t ModelPoint     = 0x0043C1C0;
// void (int node, int x, int y, int z): scale (4096 = 1, all 0 hides),
// rotation and position of a named model node.
inline constexpr Code NodeSetScale = {0x004CCB20, 6, {0x8B, 0x15, 0x10, 0x24, 0xB6, 0x00}};
inline constexpr Code NodeSetRotation = {0x004CCC70, 6, {0x8B, 0x15, 0x10, 0x24, 0xB6, 0x00}};
inline constexpr Code NodeSetPosition = {0x004CCE30, 6, {0x8B, 0x15, 0x10, 0x24, 0xB6, 0x00}};
// void (int object, int x, int y, int z): sets a movable collision object's
// velocity (int16 at +0x14) and kObjectMoving, or clears both when x, y and z
// are 0 (0x487924..0x487963); nothing for an object whose kObjectInstance is
// 0 (0x48790E). The level scripts move their objects with it (level 2's duck:
// 0x419D40, by where it should be less where its instance is, read by
// 0x4879C0 at 0x419D0E).
// void (int object, int node, int** script, int* timer, int* speed): one step
// of a movable collision object's path script (levels 4 and later: 0x41C78A
// and others). Its move commands write the object's velocity directly: the
// frame's ticks times the speed toward the target, >> 7 (0x48AF44..0x48AF9F,
// 0x48B23D..0x48B2A0), and when that is 0 they clear the velocity and
// kObjectMoving (0x48AF84 -> 0x48B28B); its wait commands count by
// kFrameTicks (0x48B2C7, 0x48B325).
inline constexpr Code MoveObjectPath = {0x0048ACC0, 5, {0x83, 0xEC, 0x20, 0x53, 0x55}};
// void (int object, int x, int y, int z): sets a movable collision object's
// spin (int16 at +0x20) and kObjectTurning (0x48797D..0x4879AB); nothing for
// an object whose kObjectInstance is 0. Called by level scripts (level 4's
// truck at 0x41CA37..0x41CB1C) and TiltObject (0x49EE36).
inline constexpr Code SetObjectSpin = {0x00487970, 7, {0x8B, 0x44, 0x24, 0x04, 0x8D, 0x0C, 0x40}};
// int (int object): a movable collision object's int16 at kObjectFlags, with
// the contact flags (0x488580..0x488592). Outside a player's collision pass
// the mod has every player's contacts in them; a level script testing what
// the player in kPlayer stands on through it sees the others' too.
inline constexpr uintptr_t ObjectFlags    = 0x00488580;
inline constexpr Code SetObjectVelocity = {0x00487900, 5, {0x8B, 0x44, 0x24, 0x04, 0x56}};
inline constexpr Code WorldUpdate = {0x004086F0, 6, {0x81, 0xEC, 0x04, 0x01, 0x00, 0x00}};  // void (): creatures near the camera
inline constexpr Code BuildDrawList = {0x004A28B0, 6, {0x8B, 0x0D, 0xD0, 0xF1, 0x52, 0x00}};  // void (): creatures, then the player
// int (int level): loads and starts a level; the level loop leaves it when the
// result is not 0 (0x49DBCE).
inline constexpr Code LevelStart = {0x00414720, 5, {0x53, 0x55, 0x56, 0x33, 0xDB}};
inline constexpr Code PlayerRestart = {0x00414110, 7, {0x83, 0x3D, 0x8C, 0x27, 0x88, 0x00, 0x0C}};  // void (): after a death
inline constexpr Code MainMenu = {0x00437C40, 5, {0x51, 0x53, 0x55, 0x56, 0x57}};  // int (): 1 back to the title screen
inline constexpr Code RenderFrame = {0x00440F70, 5, {0xA1, 0x5C, 0x9C, 0x55, 0x00}};  // void (int drawWorld)
inline constexpr Code FramePump = {0x004909E0, 6, {0xD9, 0x05, 0x74, 0x86, 0x50, 0x00}};  // void (): messages, ReadPad, ScreenMetrics
inline constexpr uintptr_t ScreenMetrics  = 0x00490BF0;  // void (): screen size from the device's render rectangle
inline constexpr Code EndScene = {0x004B2DE0, 5, {0xE8, 0xEB, 0x8C, 0xFF, 0xFF}};  // void (int flip)
// void (int): draws the level's background picture through the 2D sprite
// path (0x4B8CC0 at 0x48F522, 0x48F58F, 0x48F5C8); RenderFrame calls it after
// BeginScene (0x441260) and then clears only the depth, not the colour,
// when one is set (0x5D2A90 or 0x55A0E0, 0x4411BB..0x4411ED).
// void (game::SpriteNode*): queues a 2D sprite in kSpriteList, to be drawn by
// RenderFrame later; 0x4B8CC0 queues every sprite this way unless its depth
// is 0x80000000, which it draws at once (0x4B8D97..0x4B8DAB).
inline constexpr Code QueueSprite = {0x004B8DD0, 10, {0x8B, 0x44, 0x24, 0x04, 0x8B, 0x15, 0xC0, 0x4A, 0x88, 0x00}};
inline constexpr Code DrawBackdrop = {0x0048F410, 5, {0xA1, 0x54, 0x0A, 0x50, 0x00}};
// void (): the cutscene letterbox, two black bars from the top and bottom
// edges, grown to 25 steps (0x559C60) while 0x50A1F8 is set (0x440EC5); RenderFrame
// calls it after the 2D (0x4418DF).
inline constexpr Code DrawLetterbox = {0x00440E90, 8, {0x83, 0xEC, 0x14, 0xA1, 0xF8, 0xA1, 0x50, 0x00}};
// void (): the screen fade, one overlay at (0, 0) sized 1 x 1 (0x44DF69)
// coloured from 0x54DE9C, 0x554038 and 0x54DD6C, none while all are 0x80
// (0x44DD90..0x44DDA9); RenderFrame calls it last (0x4418E4).
inline constexpr Code DrawScreenFade = {0x0044DD80, 6, {0x66, 0xA1, 0x9C, 0xDE, 0x54, 0x00}};
inline constexpr Code DrawSprite = {0x004B68B0, 6, {0x81, 0xEC, 0x90, 0x00, 0x00, 0x00}};  // void (game::SpriteNode*)
// void (7 ints): a menu box, its fill and four border lines as five sprites
// (0x493F40 at 0x401B84..0x401C19); the pause and token menus (0x4A02A9,
// 0x49FF37) and the talk text box (0x401C30) draw theirs with it.
inline constexpr Code DrawBox = {0x00401B60, 5, {0x53, 0x8B, 0x5C, 0x24, 0x14}};
// void (const game::Camera*): the renderer's camera; it also makes it the
// sounds' listener (0x446FC0 sets 0x555314.. and 0x555334..), which a
// positioned sound is measured from when it starts (0x4A3810..0x4A38E4).
inline constexpr uintptr_t SetViewCamera  = 0x004CE050;
// int (const int* a, const int* b, int range): 1 when a and b (x, y, z), in
// units of 256, are nearer than range (0x49F400..0x49F450).
inline constexpr uintptr_t Near           = 0x0049F400;
// void (const void* object, int time, int): turns the camera of the player in
// kPlayer to `object` (kCameraLookAt).
inline constexpr uintptr_t CameraTo       = 0x004020F0;
// void (const int* lookAt, const int* place): sets the camera path of the
// player in kPlayer (0x52B7E8..0x52B80E, in kPlayerState) from the two points
// (0x402030..0x4020E8); the boss scripts call it with kCameraLookAt and
// kCameraPlace after setting them for a scene.
inline constexpr uintptr_t CameraPath     = 0x00402030;
// void (int node, int* xyz): a named model node's position, in kPlayer's
// units (level 4 compares it with kPlayer, 0x41BC2E..0x41BC42; NodeSetPosition
// takes it >> 7, 0x41C64F..0x41C669); nothing without a scene
// (0x4CCEF0..0x4CCF01).
inline constexpr uintptr_t NodePosition   = 0x004CCEF0;
// void (): sets kViewWobble to 1 (0x4CE020); called only by PlayerStep4A2D80
// (0x4A32D1), in the block that tints the screen for the water, when the
// depth it works out from 0x53C628 and the camera's y (0x4A329B..0x4A32CD) is
// 0.
inline constexpr Code StartViewWobble = {0x0044F820, 3, {0x6A, 0x01, 0xE8}};
inline constexpr Code GameLog = {0x004A66A0, 5, {0xA1, 0x38, 0x2F, 0x88, 0x00}};  // void (const char* fmt, ...): toy2.log
inline constexpr Code GameFatal = {0x004A8710, 10, {0x8B, 0x44, 0x24, 0x04, 0x81, 0xEC, 0x00, 0x05, 0x00, 0x00}};  // void (const char* fmt, ...): toy2.err, message box, exit
inline constexpr Code GameWarn = {0x004A87E0, 5, {0xA1, 0x98, 0x26, 0xB6, 0x00}};  // void (const char* fmt, ...): "WarnError" message box
inline constexpr Code GameDebugPrint = {0x004A8870, 10, {0x8B, 0x4C, 0x24, 0x04, 0x81, 0xEC, 0x00, 0x04, 0x00, 0x00}};  // void (const char* fmt, ...): debugger output
inline constexpr Code D3DError = {0x00431900, 6, {0x81, 0xEC, 0x00, 0x08, 0x00, 0x00}};  // void (const char* call, HRESULT)
}  // namespace fn

}  // namespace ts2::game::addr
