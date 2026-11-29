// Level 7's own hooks: its springs and lifts throw the player on them, the
// egg's chick shows while the egg is on, its sounds play once a frame, its
// dispensers make one particle per player, its locks take every player's
// bolts and its boss fights once its talk is over.

#include "mod/levels/levels.hpp"

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>

#include "game/levels/level7.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
namespace addr = game::addr;
namespace level7 = game::addr::level7;
using players::g;
using players::game_fn;

using ObjectFlagsFn = int(__cdecl*)(int object);

// The spring on surface 8 throws the player in kPlayer as its count passes
// 6, a count the frame's ticks advance in player 1's run: it threw player 1
// when player 2 stepped on it. It is for the player whose run starts the
// count, until the count is back at 0; at 0 for each player's own run, as
// for the game's one run.
int g_springOwner = -1;
int32_t g_springCountBefore = 0;
int32_t g_springTicks = 0;

void __cdecl springStart(hook::Registers*) {
    g_springCountBefore = mem<int32_t>(level7::kSpringCount);
    const int slot = g_springCountBefore != 0 && players::has(g_springOwner) ? g_springOwner : -1;
    const bool advances = players::ownScriptRun() && (slot < 0 || slot == g.current);
    g_springTicks = advances ? players::scriptFrameTicks() : 0;
}

void __cdecl springEnd(hook::Registers*) {
    const int32_t count = mem<int32_t>(level7::kSpringCount);
    if (count == 0) g_springOwner = -1;
    else if (g_springCountBefore == 0) g_springOwner = g.current;
}

// The spring on object 0 reads the player's own contacts: every player's
// were there, so player 1's run threw him when player 2 stood on it.
ObjectFlagsFn g_objectFlags = nullptr;

int __cdecl standTest(int object) { return players::ownObjectFlags(object, g_objectFlags(object)); }

// A lift throws the player in kPlayer when it reaches its top with someone
// on it, once, in whichever run sees the top. When that run's player is not
// on it, the throw runs as a player who is.
int g_liftFrom = -1;

bool standsOn(int slot, int object, int flags) {
    return (players::playerObjectFlags(slot, object, flags) & (addr::kObjectTouched | addr::kObjectStoodOn)) ==
           addr::kObjectStoodOn;
}

template <size_t N>
void __cdecl liftThrowStart(hook::Registers*) {
    const int object = level7::kLiftThrows[N].object;
    const int flags = game_fn<ObjectFlagsFn>(addr::fn::ObjectFlags)(object);
    if (standsOn(g.current, object, flags)) return;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !players::alive(slot) || !standsOn(slot, object, flags)) continue;
        g_liftFrom = g.current;
        players::switchTo(slot);
        return;
    }
}

void __cdecl liftThrowEnd(hook::Registers*) {
    if (g_liftFrom < 0) return;
    players::switchTo(g_liftFrom);
    g_liftFrom = -1;
}

// The chick shows while the egg is on: a run that hides the egg from its
// player saw it off and hid the chick, and the last run of the frame is
// player 1's.
void __cdecl chickHide(hook::Registers*) {
    if (players::eventState(level7::kEggEvent) != 0 && mem<int32_t>(level7::kDoorTimer) == 0)
        mem<uint8_t>(level7::kChickFlags) |= level7::kChickShown;
}

// The locks let bolts through while the player in kPlayer has none in flight,
// and the last run of the frame is player 1's: player 2's bolts passed
// through them unless player 1 had one in flight too. They take bolts while
// any player has one in flight.
void __cdecl lockShots(hook::Registers* registers) { registers->eax = static_cast<uint32_t>(players::fewestShots()); }

// The sounds that play every frame play once, in LevelFrame's run: every run
// of the script played them, three times a frame with two players.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl frameSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_startSound(sound, at);
}

// A dispenser makes a particle for a player in its box in his own run only,
// as the game makes one for its one player: player 1's extra run made him a
// second, with its sound. The particle is updated as the player whose run
// made it (particleEntry), so each player's run keeps making his own.
using InBoxFn = int(__cdecl*)(const void* point, int minX, int maxX, int minZ, int maxZ);
InBoxFn g_inBox = nullptr;

int __cdecl dispenserBox(const void* point, int minX, int maxX, int minZ, int maxZ) {
    return players::ownScriptRun() ? g_inBox(point, minX, maxX, minZ, maxZ) : 0;
}

// The boss's fight waits for the end of its talk.
constexpr boss::TalkWait kBossTalk = {level7::kBossTalkCall, level7::kBossTalkCallAt, level7::kBossStart,
                                      level7::kBossTalkTimerRead};

bool installOnceAFrame() {
    for (const hook::Code& call : level7::kSoundCall)
        if (!hook::codeMatches(call, "level 7 sound call")) return false;
    for (const hook::Code& call : level7::kDispenserBoxCall)
        if (!hook::codeMatches(call, "level 7 dispenser box call")) return false;
    uintptr_t previous = 0;
    for (uintptr_t at : level7::kSoundCalls) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&frameSound), &previous, "level 7 sound")) return false;
        g_startSound = reinterpret_cast<StartSoundFn>(previous);
    }
    for (uintptr_t at : level7::kDispenserBoxCalls) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&dispenserBox), &previous, "level 7 dispenser box"))
            return false;
        g_inBox = reinterpret_cast<InBoxFn>(previous);
    }
    return hook::installInline(level7::kChickHide, &chickHide, "Level7ChickHide");
}

template <size_t... N>
bool installLiftThrows(std::index_sequence<N...>) {
    return ((hook::installInline(level7::kLiftThrows[N].start, &liftThrowStart<N>, "Level7LiftThrow") &&
             hook::installInline(level7::kLiftThrows[N].end, &liftThrowEnd, "Level7LiftThrowEnd")) &&
            ...);
}

bool installSprings() {
    const auto ticks = static_cast<uint32_t>(addr::kFrameTicks);
    const auto ours = reinterpret_cast<uint32_t>(&g_springTicks);
    const hook::Patch32 patches[] = {
        {level7::kSpringTicksReads[0], ticks, ours},
        {level7::kSpringTicksReads[1], ticks, ours},
    };
    uintptr_t previous = 0;
    if (!hook::matches(patches, "level 7 spring ticks") ||
        !hook::codeMatches(level7::kStandTestCall, "level 7 stand test call") ||
        !hook::redirectCall(level7::kStandTestCallAt, reinterpret_cast<void*>(&standTest), &previous,
                            "level 7 stand test"))
        return false;
    g_objectFlags = reinterpret_cast<ObjectFlagsFn>(previous);
    return hook::installInline(level7::kSpringStart, &springStart, "Level7SpringStart") &&
           hook::installInline(level7::kSpringEnd, &springEnd, "Level7SpringEnd") && hook::apply(patches);
}

}  // namespace

bool installLevel7() {
    return installSprings() && installLiftThrows(std::make_index_sequence<std::size(level7::kLiftThrows)>()) &&
           installOnceAFrame() && hook::installInline(level7::kLockShots, &lockShots, "Level7LockShots") &&
           boss::installTalkWait(kBossTalk, "level 7 boss talk");
}

bool level7InZone(const uint8_t* creature, int slot) {
    return !boss::isUpdate(creature, level7::kBossUpdate) || boss::cameraArea(slot) == level7::kBossArea;
}

}  // namespace ts2::levels
