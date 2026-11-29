// Boss 4's own hooks (the game's level 12): the boss's intro and death play
// for every player as they do for the game's one player, its shots chase the
// player nearest to it, and what happens once a frame in the game happens
// once.

#include "mod/levels/levels.hpp"

#include <cstdint>

#include "game/levels/boss4.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
namespace boss4 = game::addr::boss4;
using players::g;

// The intro sets the scene's points for the current player only, and then
// moves his camera by kFrameTicks, which only LevelFrame's run has: the
// others' cameras take his once it has set and moved them.
void __cdecl bossIntroSet(hook::Registers*) {
    if (boss::inScene(g.current)) boss::shareSceneCamera();
}

void __cdecl bossPhaseTest(hook::Registers*) {
    if (players::mainScriptRun() && boss::inScene(g.current) && mem<int32_t>(boss4::kBossPhase) == 1)
        boss::shareSceneCamera();
}

// The script has started the level end of the player in kPlayer.
void __cdecl bossDeathEnd(hook::Registers*) { boss::startLevelEnds(); }

// The sounds and particles the game starts once a frame start once, in
// LevelFrame's run.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_ambientSound = nullptr;
StartSoundFn g_riseSound = nullptr;

void __cdecl ambientSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_ambientSound(sound, at);
}

void __cdecl riseSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_riseSound(sound, at);
}

using ParticleAddFn = void*(__cdecl*)(int, int, int, int, int, int, int, int, int, int);
ParticleAddFn g_riseParticle = nullptr;

// The script does not read what it returns (0x42BCBD..0x42BCC0).
void* __cdecl riseParticle(int x, int y, int z, int vx, int vy, int vz, int a, int b, int c, int kind) {
    return players::mainScriptRun() ? g_riseParticle(x, y, z, vx, vy, vz, a, b, c, kind) : nullptr;
}

// The boss fires in LevelFrame's run, so its shots were player 1's and the
// homing one chased him only: each shot is the player's the boss's update
// runs as, the living player nearest to it.
ParticleAddFn g_bossShot = nullptr;

void* __cdecl bossShot(int x, int y, int z, int vx, int vy, int vz, int a, int b, int c, int kind) {
    void* shot = g_bossShot(x, y, z, vx, vy, vz, a, b, c, kind);
    if (players::anyOthers())
        players::setParticleOwner(shot, players::nearestPlayer(&mem<uint8_t>(game::addr::kCreatureRecords)));
    return shot;
}

bool installScenes() {
    return boss::redirectCameraCall(boss4::kBossIntroCall, boss4::kBossIntroCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 4 intro camera") &&
           boss::redirectCameraCall(boss4::kBossDeathCall, boss4::kBossDeathCallAt,
                                    reinterpret_cast<void*>(&boss::cameraCall), "boss 4 death camera") &&
           hook::installInline(boss4::kBossIntroSet, &bossIntroSet, "Boss4IntroSet") &&
           hook::installInline(boss4::kBossPhaseTest, &bossPhaseTest, "Boss4PhaseTest") &&
           hook::installInline(boss4::kBossDeathEnd, &bossDeathEnd, "Boss4DeathEnd");
}

bool installOnce() {
    if (!hook::codeMatches(boss4::kAmbientSoundCall, "boss 4 sound call") ||
        !hook::codeMatches(boss4::kRiseSoundCall, "boss 4 rise sound call") ||
        !hook::codeMatches(boss4::kRiseParticleCall, "boss 4 rise particle call") ||
        !hook::codeMatches(boss4::kBossShotCall, "boss 4 shot call"))
        return false;
    uintptr_t previous = 0;
    if (!hook::redirectCall(boss4::kAmbientSoundCallAt, reinterpret_cast<void*>(&ambientSound), &previous,
                            "boss 4 sound"))
        return false;
    g_ambientSound = reinterpret_cast<StartSoundFn>(previous);
    if (!hook::redirectCall(boss4::kRiseSoundCallAt, reinterpret_cast<void*>(&riseSound), &previous,
                            "boss 4 rise sound"))
        return false;
    g_riseSound = reinterpret_cast<StartSoundFn>(previous);
    if (!hook::redirectCall(boss4::kRiseParticleCallAt, reinterpret_cast<void*>(&riseParticle), &previous,
                            "boss 4 rise particle"))
        return false;
    g_riseParticle = reinterpret_cast<ParticleAddFn>(previous);
    if (!hook::redirectCall(boss4::kBossShotCallAt, reinterpret_cast<void*>(&bossShot), &previous, "boss 4 shot"))
        return false;
    g_bossShot = reinterpret_cast<ParticleAddFn>(previous);
    return true;
}

}  // namespace

bool installBoss4() { return installScenes() && installOnce(); }

}  // namespace ts2::levels
