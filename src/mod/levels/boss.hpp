#pragma once
// What the boss levels share. Their scripts show the player in kPlayer the
// boss's intro, hits and death by turning his camera to it (CameraTo), and
// move on when his kCameraTurnTimer runs out; with several players every
// player in the scene sees them, as the game's one player does, and every
// player's timer agrees.

#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::levels::boss {

// Whether player `slot` is in the scene: he has a Buzz and is not watching
// (a watcher runs no script).
bool inScene(int slot);

// Redirects the script's call of CameraTo at `callAt`, after checking `call`,
// to `handler`.
bool redirectCameraCall(const hook::Code& call, uintptr_t callAt, void* handler, const char* name);

// Turns the camera of every player in the scene to `object`: the current
// player's as the call did, the others' with kPlayer moved by `shift` along
// x and z, as the script moved the current player's for the call.
void cameraToAll(const void* object, int time, int a3, int32_t shift);

// A redirected call of CameraTo the script makes without moving kPlayer.
void __cdecl cameraCall(const void* object, int time, int a3);

// Copies the current player's kCameraLookAt and kCameraPlace to every other
// player in the scene.
void shareSceneCamera();

// Redirects the script's call of CameraPath at `callAt`, after checking
// `call`: the scene's points the script set for the current player are
// every player's in the scene, and each sets his camera path from them.
bool redirectScenePathCall(const hook::Code& call, uintptr_t callAt, const char* name);

// Starts the level end (kEventState 1) of every other player in the scene
// whose kEventState is 0, as the script started the current player's.
void startLevelEnds();

// Returns the player in the scene nearest to (x, z), the current player on a
// tie.
int nearestInScene(int32_t x, int32_t z);

// A fight that starts once the boss's talk is over: the script starts the
// talk for the player in kPlayer (StartTalk at `talkCallAt`, checked by
// `talkCall`), then starts the fight in the first run whose kTalkTimer
// (operand `timerRead`) reads 0. The talk timer is each player's own, so
// another player's run read his own as 0 and the fight began during the
// talk. The test reads the talker's timer, loaded at `start`, on every path
// into it.
struct TalkWait {
    hook::Code talkCall;
    uintptr_t talkCallAt;
    hook::Code start;
    uintptr_t timerRead;
};
bool installTalkWait(const TalkWait& wait, const char* name);

// A normal level's boss fights the player in kPlayer only in a place its
// update tests, and goes home or holds off outside it; the update runs as
// the nearest player in that place (Level::inZone). The tests read:
// whether `creature`'s type callback (kCreatureCallback) is `update`,
bool isUpdate(const uint8_t* creature, uintptr_t update);
// player `slot`'s kPlayer y,
int32_t playerY(int slot);
// and the camera area his creature updates read (his view's kCameraArea).
int32_t cameraArea(int slot);

}  // namespace ts2::levels::boss
