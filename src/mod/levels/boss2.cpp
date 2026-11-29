// Boss 2's own hooks (the game's level 3): the boss's intro, hits and death
// play for every player as they do for the game's one player, its throw
// homes on the player it chases and it takes every player's bolts.

#include "mod/levels/levels.hpp"

#include <cstdint>

#include "game/levels/boss2.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

namespace boss2 = game::addr::boss2;
using players::g;

// The boss's death turns the cameras with kPlayer moved, as the script moves
// it for the call.
void __cdecl bossDeathCamera(const void* object, int time, int a3) {
    boss::cameraToAll(object, time, a3, boss2::kBossCameraShift);
}

// The script has started the level end of the player in kPlayer.
void __cdecl bossDeathEnd(hook::Registers*) { boss::startLevelEnds(); }

// The boss falls once a frame, in LevelFrame's run, and each player's
// look-at point rises once a frame, in his own run: every run stepped both,
// so the boss fell three times as fast with two players and player 1's
// camera rose twice as fast.
void __cdecl bossFall(hook::Registers* registers) {
    if (!players::mainScriptRun()) {
        registers->edx -= registers->eax;
        registers->ecx = INT32_MAX;
    }
    if (!players::ownScriptRun()) registers->ebx -= boss2::kBossTargetRise;
}

// The boss's throw homes on the player in kPlayer of the context it is
// updated in, the player who made it (particleEntry); the script made it in
// LevelFrame's run, player 1's. It is made as the player the boss's update
// runs as, the nearest.
using ParticleAddFn = void*(__cdecl*)(int, int, int, int, int, int, int, int, int, int);
ParticleAddFn g_particleAdd = nullptr;

void* __cdecl bossThrow(int x, int y, int z, int a4, int a5, int a6, int a7, int a8, int a9, int kind) {
    const int slot = players::nearestPlayer(reinterpret_cast<const uint8_t*>(game::addr::kCreatureRecords));
    if (slot == g.current) return g_particleAdd(x, y, z, a4, a5, a6, a7, a8, a9, kind);
    const int from = g.current;
    players::switchTo(slot);
    void* particle = g_particleAdd(x, y, z, a4, a5, a6, a7, a8, a9, kind);
    players::switchTo(from);
    return particle;
}

// The boss lets bolts through while the player in kPlayer has none in
// flight, and its update runs as the nearest player: the bolts of a player
// further away passed through it. It takes bolts while any player has one in
// flight.
int32_t g_fewestShots = game::addr::kShotsFull;

void __cdecl bossUpdate(hook::Registers*) { g_fewestShots = players::fewestShots(); }

bool installBolts() {
    const auto ours = reinterpret_cast<uint32_t>(&g_fewestShots);
    const hook::Patch32 patches[] = {{boss2::kBossShotsRead, static_cast<uint32_t>(game::addr::kShotsLeft), ours}};
    return hook::matches(patches, "boss 2 shots read") &&
           hook::installInline(boss2::kBossUpdate, &bossUpdate, "Boss2Update") && hook::apply(patches);
}

bool installThrow() {
    uintptr_t previous = 0;
    if (!hook::codeMatches(boss2::kBossThrowCall, "boss 2 throw call") ||
        !hook::redirectCall(boss2::kBossThrowCallAt, reinterpret_cast<void*>(&bossThrow), &previous,
                            "boss 2 throw"))
        return false;
    g_particleAdd = reinterpret_cast<ParticleAddFn>(previous);
    return true;
}

}  // namespace

bool installBoss2() {
    return boss::redirectCameraCall(boss2::kBossIntroCall, boss2::kBossIntroCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 2 intro camera") &&
           boss::redirectCameraCall(boss2::kBossHitCall, boss2::kBossHitCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 2 hit camera") &&
           boss::redirectCameraCall(boss2::kBossDeathCameraCall, boss2::kBossDeathCameraCallAt,
                                    reinterpret_cast<void*>(&bossDeathCamera), "boss 2 death camera") &&
           hook::installInline(boss2::kBossDeathEnd, &bossDeathEnd, "Boss2DeathEnd") &&
           hook::installInline(boss2::kBossFall, &bossFall, "Boss2Fall") && installThrow() && installBolts();
}

}  // namespace ts2::levels
