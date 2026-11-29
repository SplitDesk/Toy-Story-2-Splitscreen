// Level 4's own hooks.

#include "mod/levels/levels.hpp"

#include "game/levels/level4.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
using game::Player;
namespace addr = game::addr;
namespace level4 = game::addr::level4;
using players::g;
using players::game_fn;

// int (const int* a, const int* b, int range): whether a and b are within
// range (0x49F400).
using NearFn = int(__cdecl*)(const int32_t* a, const int32_t* b, int range);
NearFn g_near = nullptr;

// The gate opens while any player is near it, as it does for the game's one
// player: each run of the script tests only the player in kPlayer, so player
// 1's runs closed it again under another player. Every run's test is
// whether a player who plays on is near; the current player is measured
// first, with the game's own test.
int __cdecl gateNear(const int32_t* point, const int32_t* player, int range) {
    if (g_near(point, player, range)) return 1;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current && players::alive(slot) &&
            g_near(point, reinterpret_cast<const int32_t*>(&players::varOf<Player>(slot, addr::kPlayer)), range))
            return 1;
    return 0;
}

// The gate moves a step a run; it moves only in LevelFrame's run, once a
// frame as in the game. The extra runs take their step back.
void __cdecl gateOpenStep(hook::Registers* registers) {
    if (!players::mainScriptRun()) registers->eax += level4::kGateStep;
}

void __cdecl gateCloseStep(hook::Registers* registers) {
    if (!players::mainScriptRun()) registers->eax -= level4::kGateStep;
}

// The paint's timers count by the frame's ticks, which the extra runs of the
// script do not have: a press in another player's run left kPourTimer at its
// start value 0x3C, and the next run put the colour into the can a second
// time. The press now counts in the presser's own run, as in the game's one
// run, and the pour then counts only in his own runs until it is done. The
// mix counts in LevelFrame's run. With nothing running, each player's own run
// counts, so a press counts in the run that makes it.
int g_pourOwner = -1;
int32_t g_paintTicks = 0;

void __cdecl paintStart(hook::Registers*) {
    const int32_t pour = mem<int32_t>(level4::kPourTimer);
    if (pour <= 0) g_pourOwner = -1;
    const int32_t ticks = players::scriptFrameTicks();
    if (mem<int32_t>(level4::kMixTimer) > 0) {
        g_paintTicks = players::mainScriptRun() ? ticks : 0;
    } else if (pour > 0) {
        const int owner = players::has(g_pourOwner) ? g_pourOwner : 0;
        g_paintTicks = players::ownScriptRun() && g.current == owner ? ticks : 0;
    } else {
        g_paintTicks = players::ownScriptRun() ? ticks : 0;
    }
}

// The player who pressed the last colour.
int g_lastPresser = -1;

void __cdecl paintPress(hook::Registers*) { g_pourOwner = g_lastPresser = g.current; }

// The token the paint gives is shown to the player who pressed the last
// colour: 0x4A0DB0 turns the camera of the player in kPlayer to it, and the
// script calls it in whichever run sees the paint done.
using TokenFn = void(__cdecl*)(int token, int noCamera);
TokenFn g_token = nullptr;

void __cdecl paintToken(int token, int noCamera) {
    const int slot = players::alive(g_lastPresser) ? g_lastPresser : g.current;
    if (slot == g.current) return g_token(token, noCamera);
    const int from = g.current;
    players::switchTo(slot);
    g_token(token, noCamera);
    players::switchTo(from);
}

bool installPaint() {
    uintptr_t previous = 0;
    if (!hook::codeMatches(level4::kPaintTokenCall, "level 4 paint token call")) return false;
    const hook::Patch32 patches[] = {
        {level4::kMixTicksRead, static_cast<uint32_t>(addr::kFrameTicks), reinterpret_cast<uint32_t>(&g_paintTicks)},
        {level4::kPourTicksRead, static_cast<uint32_t>(addr::kFrameTicks), reinterpret_cast<uint32_t>(&g_paintTicks)},
    };
    return hook::matches(patches, "level 4 paint ticks") &&
           hook::installInline(level4::kPaintStart, &paintStart, "PaintStart") &&
           hook::installInline(level4::kPaintPress, &paintPress, "PaintPress") && hook::apply(patches) &&
           hook::redirectCall(level4::kPaintTokenCallAt, reinterpret_cast<void*>(&paintToken), &previous,
                              "level 4 paint token") &&
           (g_token = reinterpret_cast<TokenFn>(previous)) != nullptr;
}

// The truck's turning sound plays once a frame, in LevelFrame's run, which
// turns the truck: every run of the script played it, three times a frame
// with two players.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl truckSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_startSound(sound, at);
}

bool installTruckSound() {
    for (const hook::Code& call : level4::kTruckSoundCall)
        if (!hook::codeMatches(call, "level 4 truck sound call")) return false;
    for (uintptr_t at : level4::kTruckSoundCalls) {
        uintptr_t previous = 0;
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&truckSound), &previous, "level 4 truck sound"))
            return false;
        g_startSound = reinterpret_cast<StartSoundFn>(previous);
    }
    return true;
}

// A piston runs while the player in kPlayer is near it, by the frame's ticks:
// only player 1's run has them, so a piston near another player alone did
// not move. It now runs once a frame, in LevelFrame's run, as the current
// player when he is near it, else as the first other player who is (the
// game's own test, NodePosition and Near), so its cycle counts and its slam
// shakes that player's camera.
using PistonFn = void(__cdecl*)(int, int, int, int node, int, int, int, int, int);
using NodePositionFn = void(__cdecl*)(int node, int32_t* xyz);
PistonFn g_piston = nullptr;

int pistonPlayer(int node) {
    int32_t at[3] = {};
    game_fn<NodePositionFn>(addr::fn::NodePosition)(node, at);
    const auto inRange = game_fn<NearFn>(addr::fn::Near);
    auto isNear = [&](int slot) {
        return players::alive(slot) &&
               inRange(at, reinterpret_cast<const int32_t*>(&players::varOf<Player>(slot, addr::kPlayer)),
                    level4::kPistonRange);
    };
    if (isNear(g.current)) return g.current;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (isNear(slot)) return slot;
    return g.current;
}

void __cdecl piston(int a1, int a2, int a3, int node, int a5, int a6, int a7, int a8, int a9) {
    if (!players::mainScriptRun()) return;
    const int slot = pistonPlayer(node);
    if (slot == g.current) return g_piston(a1, a2, a3, node, a5, a6, a7, a8, a9);
    const int from = g.current;
    players::switchTo(slot);
    g_piston(a1, a2, a3, node, a5, a6, a7, a8, a9);
    players::switchTo(from);
}

bool installPistons() {
    for (const hook::Code& call : level4::kPistonCall)
        if (!hook::codeMatches(call, "level 4 piston call")) return false;
    for (uintptr_t at : level4::kPistonCalls) {
        uintptr_t previous = 0;
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&piston), &previous, "level 4 piston")) return false;
        g_piston = reinterpret_cast<PistonFn>(previous);
    }
    return true;
}

}  // namespace

bool installLevel4() {
    // The boss's fight waits for the end of its talk.
    constexpr boss::TalkWait bossTalk = {level4::kBossTalkCall, level4::kBossTalkCallAt, level4::kBossStart,
                                         level4::kBossTalkTimerRead};
    if (!installPaint() || !installTruckSound() || !boss::installTalkWait(bossTalk, "level 4 boss talk") ||
        !installPistons())
        return false;
    uintptr_t previous = 0;
    if (!hook::codeMatches(level4::kGateNearCall, "level 4 gate test call") ||
        !hook::installInline(level4::kGateOpenStep, &gateOpenStep, "GateOpenStep") ||
        !hook::installInline(level4::kGateCloseStep, &gateCloseStep, "GateCloseStep") ||
        !hook::redirectCall(level4::kGateNearCallAt, reinterpret_cast<void*>(&gateNear), &previous,
                            "level 4 gate test"))
        return false;
    g_near = reinterpret_cast<NearFn>(previous);
    return true;
}

bool level4InZone(const uint8_t* creature, int slot) {
    return !boss::isUpdate(creature, level4::kBossUpdate) || boss::playerY(slot) < level4::kBossZoneTop;
}

}  // namespace ts2::levels
