// Boss 5's own hooks (the game's level 15): the intro, the bosses' fall and
// the end play for every player as they do for the game's one player, and
// the sound the game starts once a frame starts once.

#include "mod/levels/levels.hpp"

#include <cstdint>

#include "game/levels/boss5.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
namespace addr = game::addr;
namespace boss5 = game::addr::boss5;
using players::g;

// The fall's scene sets the current player's camera points after turning
// every camera: the others take them once set.
bool g_fallenSet = false;

void __cdecl fallenCall(const void* object, int time, int a3) {
    boss::cameraCall(object, time, a3);
    g_fallenSet = true;
}

void __cdecl fallenSet(hook::Registers*) {
    if (!g_fallenSet) return;
    g_fallenSet = false;
    if (boss::inScene(g.current)) boss::shareSceneCamera();
}

// In the intro and the end the script moves the current player's camera by
// kFrameTicks, which only LevelFrame's run has: the others' cameras take his
// once it has moved them.
void __cdecl phasesDone(hook::Registers*) {
    if (!players::mainScriptRun() || !boss::inScene(g.current)) return;
    const int32_t phase = mem<int32_t>(boss5::kPhase);
    const int32_t timer = mem<int32_t>(addr::kCameraTurnTimer);
    const bool introMoves = mem<int32_t>(boss5::kIntroTimer) != 0 && phase < 3 && timer > 0xF0 && timer < 0x168;
    if (introMoves || phase == 5) boss::shareSceneCamera();
}

// The sound the game starts once a frame starts once, in LevelFrame's run.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl ambientSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_startSound(sound, at);
}

bool installScenes() {
    return boss::redirectCameraCall(boss5::kIntroCall, boss5::kIntroCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 5 intro camera") &&
           boss::redirectCameraCall(boss5::kFallenCall, boss5::kFallenCallAt, reinterpret_cast<void*>(&fallenCall),
                                    "boss 5 fall camera") &&
           boss::redirectCameraCall(boss5::kEndCall, boss5::kEndCallAt, reinterpret_cast<void*>(&boss::cameraCall),
                                    "boss 5 end camera") &&
           boss::redirectScenePathCall(boss5::kIntroPathCall, boss5::kIntroPathCallAt, "boss 5 intro camera path") &&
           boss::redirectScenePathCall(boss5::kEndPathCall, boss5::kEndPathCallAt, "boss 5 end camera path") &&
           hook::installInline(boss5::kFallenSet, &fallenSet, "Boss5FallenSet") &&
           hook::installInline(boss5::kPhasesDone, &phasesDone, "Boss5PhasesDone");
}

bool installAmbientSound() {
    uintptr_t previous = 0;
    if (!hook::codeMatches(boss5::kAmbientSoundCall, "boss 5 sound call") ||
        !hook::redirectCall(boss5::kAmbientSoundCallAt, reinterpret_cast<void*>(&ambientSound), &previous,
                            "boss 5 sound"))
        return false;
    g_startSound = reinterpret_cast<StartSoundFn>(previous);
    return true;
}

}  // namespace

bool installBoss5() { return installScenes() && installAmbientSound(); }

}  // namespace ts2::levels
