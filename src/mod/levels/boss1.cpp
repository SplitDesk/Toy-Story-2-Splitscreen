// Boss 1's own hooks (the game's level 6): the boss's intro, hits and death
// play for every player as they do for the game's one player, and the boss
// runs at the nearest.

#include "mod/levels/levels.hpp"

#include <cstdint>

#include "game/levels/boss1.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
using game::Player;
namespace addr = game::addr;
namespace boss1 = game::addr::boss1;
using players::g;

// The boss's record.
constexpr uintptr_t kBoss = addr::kCreatureRecords;

// The script has set the current player's kCameraPlace after turning his
// camera to the boss; the other players' cameras turned with his.
void __cdecl bossPlaceSet(hook::Registers*) { boss::shareSceneCamera(); }

// In the intro and the death the script moves the current player's camera
// by kFrameTicks, which only LevelFrame's run has: the others' cameras take
// his once it has moved them.
void __cdecl bossPhasesDone(hook::Registers*) {
    const int32_t phase = mem<int32_t>(boss1::kBossPhase);
    if (players::mainScriptRun() && boss::inScene(g.current) && (phase == 1 || phase == 3))
        boss::shareSceneCamera();
}

// The script has started the level end of the player in kPlayer.
void __cdecl bossDeathEnd(hook::Registers*) { boss::startLevelEnds(); }

// The boss runs at the player in the scene nearest to it: every run set its
// target to the player in kPlayer, and the last run of each frame is player
// 1's.
const Player& bossTarget() {
    const auto* at = reinterpret_cast<const int32_t*>(kBoss);
    return players::varOf<Player>(boss::nearestInScene(at[0], at[2]), addr::kPlayer);
}

void __cdecl bossTargetX(hook::Registers* registers) { registers->eax = static_cast<uint32_t>(bossTarget().x); }

void __cdecl bossTargetZ(hook::Registers* registers) { registers->eax = static_cast<uint32_t>(bossTarget().z); }

// The boss fires once while any player in the scene is near it, in
// LevelFrame's run, as it fires once while the game's one player is near:
// every run tested its own player, so it fired twice at player 1.
using NearFn = int(__cdecl*)(const int32_t* a, const int32_t* b, int range);
NearFn g_near = nullptr;

int __cdecl bossShotNear(const int32_t* player, const int32_t* creature, int range) {
    if (!players::mainScriptRun()) return 0;
    if (g_near(player, creature, range)) return 1;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current && boss::inScene(slot) &&
            g_near(&players::varOf<int32_t>(slot, addr::kPlayer), creature, range))
            return 1;
    return 0;
}

// What the boss's death and its sounds do once a frame in the game happens
// in LevelFrame's run only: every run of the script did it.
using CreatureEventFn = void(__cdecl*)(void* creature, int event);
CreatureEventFn g_creatureEvent = nullptr;

void __cdecl bossBurst(void* creature, int event) {
    if (players::mainScriptRun()) g_creatureEvent(creature, event);
}

using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl bossSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_startSound(sound, at);
}

bool installCalls() {
    uintptr_t previous = 0;
    if (!hook::codeMatches(boss1::kBossShotNearCall, "boss 1 shot near call") ||
        !hook::redirectCall(boss1::kBossShotNearCallAt, reinterpret_cast<void*>(&bossShotNear), &previous,
                            "boss 1 shot near"))
        return false;
    g_near = reinterpret_cast<NearFn>(previous);
    if (!hook::codeMatches(boss1::kBossBurstCall, "boss 1 burst call") ||
        !hook::redirectCall(boss1::kBossBurstCallAt, reinterpret_cast<void*>(&bossBurst), &previous,
                            "boss 1 burst"))
        return false;
    g_creatureEvent = reinterpret_cast<CreatureEventFn>(previous);
    for (const hook::Code& call : boss1::kBossSoundCall)
        if (!hook::codeMatches(call, "boss 1 sound call")) return false;
    for (uintptr_t at : boss1::kBossSoundCalls) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&bossSound), &previous, "boss 1 sound"))
            return false;
        g_startSound = reinterpret_cast<StartSoundFn>(previous);
    }
    return true;
}

}  // namespace

bool installBoss1() {
    return boss::redirectCameraCall(boss1::kBossIntroCall, boss1::kBossIntroCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 1 intro camera") &&
           boss::redirectCameraCall(boss1::kBossHitCall, boss1::kBossHitCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 1 hit camera") &&
           boss::redirectCameraCall(boss1::kBossDeathCall, boss1::kBossDeathCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 1 death camera") &&
           hook::installInline(boss1::kBossIntroPlace, &bossPlaceSet, "Boss1IntroPlace") &&
           hook::installInline(boss1::kBossDeathPlace, &bossPlaceSet, "Boss1DeathPlace") &&
           hook::installInline(boss1::kBossPhasesDone, &bossPhasesDone, "Boss1PhasesDone") &&
           hook::installInline(boss1::kBossDeathEnd, &bossDeathEnd, "Boss1DeathEnd") &&
           hook::installInline(boss1::kBossTargetX, &bossTargetX, "Boss1TargetX") &&
           hook::installInline(boss1::kBossTargetZ, &bossTargetZ, "Boss1TargetZ") && installCalls();
}

}  // namespace ts2::levels
