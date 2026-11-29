// Level 14's own hooks: the pad puzzle runs for any player at it and takes
// each landing once, its mission belongs to its player, its sounds and drips
// start once a frame, and its boss fights once its talk is over.

#include "mod/levels/levels.hpp"

#include <cstdint>

#include "game/levels/level14.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
namespace addr = game::addr;
namespace level14 = game::addr::level14;

// The boss's fight waits for the end of its talk.
constexpr boss::TalkWait kBossTalk = {level14::kBossTalkCall, level14::kBossTalkCallAt, level14::kBossStart,
                                      level14::kBossTalkTimerRead};

// The frame, counted at LevelFrame's run, and the landing of the player in
// kPlayer in his own run: the last run of each frame is player 1's again, and
// it took his landing on a pad a second time (kLandedRead reads g_landed).
uint32_t g_frame = 0;
int32_t g_landed = 0;

void __cdecl scriptStart(hook::Registers*) {
    if (players::mainScriptRun()) ++g_frame;
    g_landed = players::ownScriptRun() ? mem<int32_t>(addr::kPlayerWord64C) : 0;
}

// The pad puzzle runs by kFrameTicks for a player near it, and only
// LevelFrame's run has them: it stood still for player 2 alone. It runs with
// the frame's ticks once a frame, in LevelFrame's run when its player is near,
// else in the first own run whose player is.
using NearFn = int(__cdecl*)(const int32_t* a, const int32_t* b, int range);
NearFn g_near = nullptr;
uint32_t g_puzzleFrame = 0;
bool g_puzzleTicks = false;
int32_t g_runTicks = 0;

int __cdecl puzzleNear(const int32_t* player, const int32_t* point, int range) {
    const int atPuzzle = g_near(player, point, range);
    if (!atPuzzle || !players::anyOthers()) return atPuzzle;
    if (players::mainScriptRun()) {
        g_puzzleFrame = g_frame;
    } else if (players::ownScriptRun() && g_puzzleFrame != g_frame) {
        g_puzzleFrame = g_frame;
        int32_t& ticks = mem<int32_t>(addr::kFrameTicks);
        g_runTicks = ticks;
        ticks = players::scriptFrameTicks();
        g_puzzleTicks = true;
    }
    return atPuzzle;
}

void __cdecl puzzleEnd(hook::Registers*) {
    if (!g_puzzleTicks) return;
    mem<int32_t>(addr::kFrameTicks) = g_runTicks;
    g_puzzleTicks = false;
}

// The sounds and drips the game starts once a frame start once: the sounds
// in LevelFrame's run, the drips in each player's own run, near his camera.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl sound(int sound, const void* at) {
    if (players::mainScriptRun()) g_startSound(sound, at);
}

using SpawnParticleFn = void*(__cdecl*)(int x, int y, int z, int a, int b);
SpawnParticleFn g_drip = nullptr;

// The script does not read what it returns (0x42EFA6).
void* __cdecl drip(int x, int y, int z, int a, int b) {
    return players::ownScriptRun() ? g_drip(x, y, z, a, b) : nullptr;
}

bool installCalls() {
    if (!hook::codeMatches(level14::kPuzzleNearCall, "level 14 puzzle near call") ||
        !hook::codeMatches(level14::kDripCall, "level 14 drip call"))
        return false;
    for (const hook::Code& call : level14::kSoundCall)
        if (!hook::codeMatches(call, "level 14 sound call")) return false;
    uintptr_t previous = 0;
    if (!hook::redirectCall(level14::kPuzzleNearCallAt, reinterpret_cast<void*>(&puzzleNear), &previous,
                            "level 14 puzzle near"))
        return false;
    g_near = reinterpret_cast<NearFn>(previous);
    for (uintptr_t at : level14::kSoundCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&sound), &previous, "level 14 sound")) return false;
        g_startSound = reinterpret_cast<StartSoundFn>(previous);
    }
    if (!hook::redirectCall(level14::kDripCallAt, reinterpret_cast<void*>(&drip), &previous, "level 14 drip"))
        return false;
    g_drip = reinterpret_cast<SpawnParticleFn>(previous);
    return true;
}

bool installPuzzle() {
    const hook::Patch32 patches[] = {{level14::kLandedRead, static_cast<uint32_t>(addr::kPlayerWord64C),
                                      reinterpret_cast<uint32_t>(&g_landed)}};
    return hook::matches(patches, "level 14 landing") &&
           hook::installInline(level14::kScriptStart, &scriptStart, "Level14ScriptStart") &&
           hook::installInline(level14::kPuzzleEnd, &puzzleEnd, "Level14PuzzleEnd") && hook::apply(patches);
}

}  // namespace

bool installLevel14() {
    return installCalls() && installPuzzle() && boss::installTalkWait(kBossTalk, "level 14 boss talk");
}

}  // namespace ts2::levels
