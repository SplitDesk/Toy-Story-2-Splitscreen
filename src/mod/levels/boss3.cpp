// Boss 3's own hooks (the game's level 9): the boss's intro, hits and death
// play for every player as they do for the game's one player, it comes down
// to and attacks any player near it, and what happens once a frame in the
// game happens once.

#include "mod/levels/levels.hpp"

#include <cstdint>

#include "game/levels/boss3.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
namespace addr = game::addr;
namespace boss3 = game::addr::boss3;
using players::g;

// In the intro and the death the script moves the current player's camera
// by kFrameTicks, which only LevelFrame's run has: the others' cameras take
// his once it has moved them.
void __cdecl bossIntroMoved(hook::Registers*) {
    if (players::mainScriptRun() && boss::inScene(g.current)) boss::shareSceneCamera();
}

void __cdecl bossPhasesDone(hook::Registers*) {
    const int32_t phase = mem<int32_t>(boss3::kBossPhase);
    if (players::mainScriptRun() && boss::inScene(g.current) && (phase == 4 || phase == 5))
        boss::shareSceneCamera();
}

// The script has started the level end of the player in kPlayer.
void __cdecl bossDeathEnd(hook::Registers*) { boss::startLevelEnds(); }

// The scene after a hit starts, lights and bursts the boss's helpers by the
// kCameraTurnTimer every player in the scene shares: every run did it, so
// they started and burst once per run. It happens in LevelFrame's run.
int32_t g_sceneTimer = 0;

void __cdecl bossScene(hook::Registers*) {
    const bool once = !players::anyOthers() || players::mainScriptRun();
    g_sceneTimer = once ? mem<int32_t>(addr::kCameraTurnTimer) : INT32_MAX;
}

// The boss comes down to the player near it, by the frame's ticks: only
// LevelFrame's run has them, so it came down to player 1 only. In that run it
// comes down to the current player when he is near, else to the first other
// player in the scene who is.
using NearFn = int(__cdecl*)(const int32_t* a, const int32_t* b, int range);
NearFn g_near = nullptr;
int32_t g_lowerY = 0;

int __cdecl bossLowerNear(const int32_t* player, const int32_t* boss, int range) {
    g_lowerY = player[1];
    if (g_near(player, boss, range)) return 1;
    if (!players::mainScriptRun()) return 0;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !boss::inScene(slot)) continue;
        const int32_t* other = &players::varOf<int32_t>(slot, addr::kPlayer);
        if (!g_near(other, boss, range)) continue;
        g_lowerY = other[1];
        return 1;
    }
    return 0;
}

// The boss attacks each player near it in his own run: the last run of each
// frame, player 1's again, attacked him a second time.
int __cdecl bossAttackNear(const int32_t* player, const int32_t* boss, int range) {
    return players::ownScriptRun() ? g_near(player, boss, range) : 0;
}

// The sound the game starts once a frame starts once, in LevelFrame's run.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl ambientSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_startSound(sound, at);
}

bool installScenes() {
    return boss::redirectCameraCall(boss3::kBossIntroCall, boss3::kBossIntroCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 3 intro camera") &&
           boss::redirectCameraCall(boss3::kBossHitCall, boss3::kBossHitCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 3 hit camera") &&
           boss::redirectCameraCall(boss3::kBossDeathCall, boss3::kBossDeathCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 3 death camera") &&
           boss::redirectScenePathCall(boss3::kBossIntroPathCall, boss3::kBossIntroPathCallAt,
                                       "boss 3 intro camera path") &&
           boss::redirectScenePathCall(boss3::kBossDeathPathCall, boss3::kBossDeathPathCallAt,
                                       "boss 3 death camera path") &&
           hook::installInline(boss3::kBossIntroMoved, &bossIntroMoved, "Boss3IntroMoved") &&
           hook::installInline(boss3::kBossPhasesDone, &bossPhasesDone, "Boss3PhasesDone") &&
           hook::installInline(boss3::kBossDeathEnd, &bossDeathEnd, "Boss3DeathEnd");
}

bool installSceneTimer() {
    const auto timer = static_cast<uint32_t>(addr::kCameraTurnTimer);
    const auto ours = reinterpret_cast<uint32_t>(&g_sceneTimer);
    const hook::Patch32 patches[] = {
        {boss3::kBossSceneTimerReads[0], timer, ours},
        {boss3::kBossSceneTimerReads[1], timer, ours},
        {boss3::kBossSceneTimerReads[2], timer, ours},
    };
    return hook::matches(patches, "boss 3 scene timer") &&
           hook::installInline(boss3::kBossScene, &bossScene, "Boss3Scene") && hook::apply(patches);
}

bool installNearCalls() {
    const auto y = static_cast<uint32_t>(addr::kPlayer + 4);
    const auto ours = reinterpret_cast<uint32_t>(&g_lowerY);
    const hook::Patch32 patches[] = {{boss3::kBossLowerYRead, y, ours}};
    uintptr_t previous = 0;
    if (!hook::codeMatches(boss3::kBossLowerNearCall, "boss 3 lower near call") ||
        !hook::codeMatches(boss3::kBossAttackNearCall, "boss 3 attack near call") ||
        !hook::matches(patches, "boss 3 lower y") ||
        !hook::redirectCall(boss3::kBossLowerNearCallAt, reinterpret_cast<void*>(&bossLowerNear), &previous,
                            "boss 3 lower near"))
        return false;
    g_near = reinterpret_cast<NearFn>(previous);
    if (!hook::redirectCall(boss3::kBossAttackNearCallAt, reinterpret_cast<void*>(&bossAttackNear), &previous,
                            "boss 3 attack near"))
        return false;
    return hook::apply(patches);
}

bool installAmbientSound() {
    uintptr_t previous = 0;
    if (!hook::codeMatches(boss3::kAmbientSoundCall, "boss 3 sound call") ||
        !hook::redirectCall(boss3::kAmbientSoundCallAt, reinterpret_cast<void*>(&ambientSound), &previous,
                            "boss 3 sound"))
        return false;
    g_startSound = reinterpret_cast<StartSoundFn>(previous);
    return true;
}

}  // namespace

bool installBoss3() { return installScenes() && installSceneTimer() && installNearCalls() && installAmbientSound(); }

}  // namespace ts2::levels
