// Level 13's own hooks: the wings tilt and the luggage moves for every
// player, what the player stands on is his own and its spring throws every
// player on it, the pads, conveyors and fans
// push each player once a frame, the fans turn and blow as in the game, the
// area's details show in the view of a player in it, and its boss fights once
// its talk is over.

#include "mod/levels/levels.hpp"

#include <cstddef>
#include <cstdint>

#include "common/log.hpp"
#include "game/levels/level13.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
namespace addr = game::addr;
namespace level13 = game::addr::level13;
using players::g;

// The boss's fight waits for the end of its talk.
constexpr boss::TalkWait kBossTalk = {level13::kBossTalkCall, level13::kBossTalkCallAt, level13::kBossStart,
                                      level13::kBossTalkTimerRead};

// The frame, counted at LevelFrame's run.
uint32_t g_frame = 0;

void __cdecl scriptStart(hook::Registers*) {
    if (players::mainScriptRun()) ++g_frame;
}

// The wings tilt by kFrameTicks in the runs whose player is in their areas,
// and only LevelFrame's run has the ticks: a wing did not tilt under player 2
// while player 1 was elsewhere. Each tilts once a frame with the frame's
// ticks, in LevelFrame's run when it gets there, else in the first own run
// that does.
using TiltFn = int(__cdecl*)(int object, int node, int angle, int a4, int min, int max, int speed);
TiltFn g_tilt = nullptr;
uint32_t g_tiltedFrame[std::size(level13::kTiltCallsAt)] = {};

template <size_t N>
int __cdecl tilt(int object, int node, int angle, int a4, int min, int max, int speed) {
    if (!players::anyOthers() || players::mainScriptRun() || !players::ownScriptRun() || g_tiltedFrame[N] == g_frame) {
        if (players::mainScriptRun()) g_tiltedFrame[N] = g_frame;
        return g_tilt(object, node, angle, a4, min, max, speed);
    }
    g_tiltedFrame[N] = g_frame;
    int32_t& ticks = mem<int32_t>(addr::kFrameTicks);
    const int32_t runTicks = ticks;
    ticks = players::scriptFrameTicks();
    const int result = g_tilt(object, node, angle, a4, min, max, speed);
    ticks = runTicks;
    return result;
}

constexpr TiltFn kTilts[] = {&tilt<0>, &tilt<1>};
static_assert(std::size(kTilts) == std::size(level13::kTiltCallsAt));

// A platform is stuck when its x and z are those the last run left, and with
// several players the next run comes before it has moved: the luggage turned
// back on every frame. It is tested in LevelFrame's run only, against the x
// and z that run left a frame before.
using PlatformFn = void(__cdecl*)(int index, int speed);
PlatformFn g_platform = nullptr;

void __cdecl platform(int index, int speed) {
    if (!players::anyOthers() || players::mainScriptRun() || index < 0 ||
        static_cast<size_t>(index) >= std::size(level13::kPlatformCallsAt)) {
        g_platform(index, speed);
        return;
    }
    auto* last = &mem<int32_t>(level13::kPlatformLastX + static_cast<uintptr_t>(index) * level13::kPlatformSize);
    const int32_t x = last[0], z = last[1];
    last[0] = INT32_MIN;
    g_platform(index, speed);
    last[0] = x;
    last[1] = z;
}

// What the player in kPlayer stands on is his own: the players' contacts
// were merged, so another player's landing threw him from a pad.
using ObjectFlagsFn = int(__cdecl*)(int object);
ObjectFlagsFn g_objectFlags = nullptr;

int g_standObject = -1;

int __cdecl standTest(int object) {
    g_standObject = object;
    return players::ownObjectFlags(object, g_objectFlags(object));
}

// A spring throws the player who lands on it: it throws every player standing
// on it with him, each by the game's own throw in his own context.
using ThrowFn = void(__cdecl*)(int speed, int mode);
ThrowFn g_throw = nullptr;

void __cdecl throwAll(int speed, int mode) {
    g_throw(speed, mode);
    if (!players::anyOthers() || g_standObject < 0) return;
    const int from = g.current;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == from || !players::alive(slot)) continue;
        const int flags = players::playerObjectFlags(slot, g_standObject, 0);
        if (players::watchingSurface())
            TS2_LOG_INFO("level 13 spring: object %d throws player %d; player %d's contact flags 0x%02X",
                         g_standObject, from + 1, slot + 1, flags);
        if (!(flags & addr::kObjectStoodOn)) continue;
        players::varOf<int32_t>(slot, addr::kPlayerWord64C) = 0;
        players::switchTo(slot);
        g_throw(speed, mode);
    }
    players::switchTo(from);
}

// Each push adds to the player's motion, so the last run of each frame,
// player 1's again, pushed him twice: each player is pushed in his own run.
using PushFn = void(__cdecl*)(int entry, int x, int y, int z);
PushFn g_push = nullptr;

void __cdecl push(int entry, int x, int y, int z) {
    if (players::ownScriptRun()) g_push(entry, x, y, z);
}

// The fans' power moved by 2 on every run, three times a frame with two
// players: it moves in LevelFrame's run only. The script's store goes to
// g_fanPower (kFanPowerStore); fanPowerUsed writes the power in LevelFrame's
// run and gives the other runs the power as it is.
int32_t g_fanPower = 0;

void __cdecl fanPowerUsed(hook::Registers* registers) {
    if (players::mainScriptRun()) {
        mem<int32_t>(level13::kFanPower) = static_cast<int32_t>(registers->ecx);
        return;
    }
    registers->ecx = static_cast<uint32_t>(mem<int32_t>(level13::kFanPower));
    registers->eax = registers->ecx;
}

// The air makes its particles in each run whose player is in the fans' area:
// they are made once a frame, in the run of the first player who is.
using AirParticleFn = void(__cdecl*)(const int32_t* point, int kind);
AirParticleFn g_airParticle = nullptr;

void __cdecl airParticle(const int32_t* point, int kind) {
    if (players::anyOthers()) {
        if (!players::ownScriptRun()) return;
        for (int slot = 0; slot < g.current; ++slot)
            if (players::alive(slot) && players::varOf<int32_t>(slot, addr::kPlayerArea) == level13::kAirArea) return;
    }
    g_airParticle(point, kind);
}

bool installCalls() {
    for (const hook::Code& call : level13::kStandTestCall)
        if (!hook::codeMatches(call, "level 13 stand test call")) return false;
    for (const hook::Code& call : level13::kPushCall)
        if (!hook::codeMatches(call, "level 13 push call")) return false;
    for (const hook::Code& call : level13::kTiltCall)
        if (!hook::codeMatches(call, "level 13 tilt call")) return false;
    for (const hook::Code& call : level13::kPlatformCall)
        if (!hook::codeMatches(call, "level 13 platform call")) return false;
    for (const hook::Code& call : level13::kThrowCall)
        if (!hook::codeMatches(call, "level 13 throw call")) return false;
    if (!hook::codeMatches(level13::kAirParticleCall, "level 13 air particle call")) return false;
    uintptr_t previous = 0;
    for (size_t n = 0; n < std::size(level13::kTiltCallsAt); ++n) {
        if (!hook::redirectCall(level13::kTiltCallsAt[n], reinterpret_cast<void*>(kTilts[n]), &previous,
                                "level 13 tilt"))
            return false;
        g_tilt = reinterpret_cast<TiltFn>(previous);
    }
    for (uintptr_t at : level13::kPlatformCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&platform), &previous, "level 13 platform")) return false;
        g_platform = reinterpret_cast<PlatformFn>(previous);
    }
    for (uintptr_t at : level13::kStandTestCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&standTest), &previous, "level 13 stand test"))
            return false;
        g_objectFlags = reinterpret_cast<ObjectFlagsFn>(previous);
    }
    for (uintptr_t at : level13::kThrowCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&throwAll), &previous, "level 13 throw")) return false;
        g_throw = reinterpret_cast<ThrowFn>(previous);
    }
    for (uintptr_t at : level13::kPushCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&push), &previous, "level 13 push")) return false;
        g_push = reinterpret_cast<PushFn>(previous);
    }
    if (!hook::redirectCall(level13::kAirParticleCallAt, reinterpret_cast<void*>(&airParticle), &previous,
                            "level 13 air particle"))
        return false;
    g_airParticle = reinterpret_cast<AirParticleFn>(previous);
    return true;
}

bool installFans() {
    const hook::Patch32 patches[] = {{level13::kFanPowerStore, static_cast<uint32_t>(level13::kFanPower),
                                      reinterpret_cast<uint32_t>(&g_fanPower)}};
    return hook::matches(patches, "level 13 fan power") &&
           hook::installInline(level13::kScriptStart, &scriptStart, "Level13ScriptStart") &&
           hook::installInline(level13::kFanPowerUsed, &fanPowerUsed, "Level13FanPower") && hook::apply(patches);
}

}  // namespace

// The area's details are shown by the area of the player in kPlayer, and the
// last run of each frame is player 1's: each view shows them by its own
// player's area.
void level13View() {
    if (!players::anyOthers()) return;
    using NodeScaleFn = void(__cdecl*)(int node, int x, int y, int z);
    const auto setScale = players::game_fn<NodeScaleFn>(addr::fn::NodeSetScale.at);
    const bool shown = mem<int32_t>(addr::kPlayerArea) == level13::kAreaNodesArea;
    const int scale = shown ? 0x1000 : 0;
    for (int node = level13::kAreaNodesFirst; node < level13::kAreaNodesEnd; ++node)
        setScale(node, scale, scale, scale);
    mem<int32_t>(level13::kAreaNodesShown) = shown ? 1 : 0;
}

bool installLevel13() {
    return installCalls() && installFans() && boss::installTalkWait(kBossTalk, "level 13 boss talk");
}

}  // namespace ts2::levels
