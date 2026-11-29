// Level 11's own hooks: what the player stands on is his own, the carried
// thing's objects follow any player carrying, the water's sound plays once a
// frame, each turret fights one player in its area, the bathroom's water is
// only in the bathroom, and its boss fights once its talk is over.

#include "mod/levels/levels.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>

#include "game/levels/level11.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
namespace addr = game::addr;
namespace level11 = game::addr::level11;

// The boss's fight waits for the end of its talk.
constexpr boss::TalkWait kBossTalk = {level11::kBossTalkCall, level11::kBossTalkCallAt, level11::kBossStart,
                                      level11::kBossTalkTimerRead};

// The two collision objects follow the carry timer of the player in kPlayer,
// and the last run of each frame is player 1's: they followed him only. They
// follow whether any player carries (kCarryRead reads g_anyCarry).
int16_t g_anyCarry = 0;

// The frame's ticks in a player's own run, 0 in the last run of the frame
// (player 1's again).
int32_t g_ownTicks = 0;

void __cdecl scriptStart(hook::Registers*) {
    g_ownTicks = players::ownScriptRun() ? players::scriptFrameTicks() : 0;
    g_anyCarry = mem<int16_t>(level11::kCarryTimer);
    if (!players::anyOthers()) return;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (players::alive(slot) && players::varOf<int16_t>(slot, level11::kCarryTimer) != 0)
            g_anyCarry = players::varOf<int16_t>(slot, level11::kCarryTimer);
}

// The water's sound plays every frame the water moves, and it moves by the
// frame's ticks in LevelFrame's run: every run played it.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl waterSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_startSound(sound, at);
}

// What the player in kPlayer stands on is his own: the players' contacts
// were merged, so another player's landing pressed a button, threw from the
// spring or rocked a platform someone else stood on.
using ObjectFlagsFn = int(__cdecl*)(int object);
ObjectFlagsFn g_objectFlags = nullptr;

int __cdecl standTest(int object) { return players::ownObjectFlags(object, g_objectFlags(object)); }

// A turret turned to and fired at the player in kPlayer in every run: player
// 1's run had the frame's ticks and the volley, the others turned it back
// toward their own players. Each turret now fights one player, as with one
// player: the nearest of those in its area and range (the game's own test)
// that is far enough for it to fire at (kTurretNearest, without the shot's
// random offset), else the nearest of them. While it can fire at the player
// it fights (still in its area and range, and far enough), it changes to
// another only after its next volley. It runs in its player's own run only,
// which turns it by his ticks (kTurretTicksReads read g_ownTicks) and fires
// the volley LevelFrame's run counted (kTurretTimerRead reads
// g_volleyTimer).
using game::Player;
using players::g;
using players::game_fn;
using TurretFn = void(__cdecl*)(int area, int node, int node2, int bit);
using NodePositionFn = void(__cdecl*)(int node, int32_t* xyz);
using NearFn = int(__cdecl*)(const int32_t* a, const int32_t* b, int range);
TurretFn g_turret = nullptr;
NearFn g_doorNear = nullptr;
int32_t g_volleyTimer = 0;

struct TurretAim {
    int target = -1;     // the player it fights
    bool volley = false; // it has had a volley at him since another became its choice
};
std::array<TurretAim, std::size(level11::kTurretNodes)> g_turretAims{};

// The player a turret would choose, and whether it can still fire at
// `current`.
struct TurretChoice {
    int best;
    bool currentFired;
};

TurretChoice turretChoice(int area, int node, int current) {
    int32_t at[3] = {};
    game_fn<NodePositionFn>(addr::fn::NodePosition)(node, at);
    const auto inRange = game_fn<NearFn>(addr::fn::Near);
    int nearest = -1, nearestFired = -1;
    int64_t best = 0, bestFired = 0;
    bool currentFired = false;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!players::alive(slot) || players::varOf<int32_t>(slot, addr::kPlayerArea) != area) continue;
        const auto& player = players::varOf<Player>(slot, addr::kPlayer);
        if (!inRange(at, reinterpret_cast<const int32_t*>(&player), level11::kTurretRange)) continue;
        const int64_t dx = static_cast<int64_t>(player.x) - at[0], dy = static_cast<int64_t>(player.y) - at[1],
                      dz = static_cast<int64_t>(player.z) - at[2];
        const int64_t distance = dx * dx + dy * dy + dz * dz;
        if (nearest < 0 || distance < best) {
            nearest = slot;
            best = distance;
        }
        const bool fired = dx * dx + dz * dz >= level11::kTurretNearest * level11::kTurretNearest;
        if (slot == current) currentFired = fired;
        if (fired && (nearestFired < 0 || distance < bestFired)) {
            nearestFired = slot;
            bestFired = distance;
        }
    }
    return {nearestFired >= 0 ? nearestFired : nearest, currentFired};
}

void aimTurret(TurretAim& aim, int area, int node) {
    const TurretChoice choice = turretChoice(area, node, aim.target);
    if (choice.best == aim.target)
        aim.volley = false;
    else if (aim.volley || !choice.currentFired)
        aim = {choice.best, false};
}

void __cdecl turret(int area, int node, int node2, int bit) {
    if (players::mainScriptRun()) g_volleyTimer = mem<int32_t>(level11::kTurretTimer);
    if (!players::anyOthers()) {
        g_turret(area, node, node2, bit);
        return;
    }
    size_t n = 0;
    while (n < std::size(level11::kTurretNodes) && level11::kTurretNodes[n] != node) ++n;
    if (n == std::size(level11::kTurretNodes)) return;
    TurretAim& aim = g_turretAims[n];
    if (players::mainScriptRun()) aimTurret(aim, area, node);
    if (!players::ownScriptRun() || aim.target != g.current) return;
    g_turret(area, node, node2, bit);
    if (g_volleyTimer > level11::kTurretVolley) aim.volley = true;
}

bool installTurrets() {
    for (const hook::Code& call : level11::kTurretCall)
        if (!hook::codeMatches(call, "level 11 turret call")) return false;
    const auto ticks = static_cast<uint32_t>(addr::kFrameTicks);
    const auto ours = reinterpret_cast<uint32_t>(&g_ownTicks);
    hook::Patch32 patches[std::size(level11::kTurretTicksReads) + 1];
    for (size_t n = 0; n < std::size(level11::kTurretTicksReads); ++n)
        patches[n] = {level11::kTurretTicksReads[n], ticks, ours};
    patches[std::size(level11::kTurretTicksReads)] = {level11::kTurretTimerRead,
                                                      static_cast<uint32_t>(level11::kTurretTimer),
                                                      reinterpret_cast<uint32_t>(&g_volleyTimer)};
    if (!hook::matches(patches, "level 11 turret reads")) return false;
    uintptr_t previous = 0;
    for (uintptr_t at : level11::kTurretCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&turret), &previous, "level 11 turret")) return false;
        g_turret = reinterpret_cast<TurretFn>(previous);
    }
    return hook::apply(patches);
}

// The bathroom's water is one height for the whole level: in single player
// the doorway drains it as the player leaves, so it is never up outside. With
// several players, a player outside the bathroom has no water, and the
// doorway drains it only when no other player is inside. Its surface nodes
// are shared and shown by the camera of the last run: each view shows them
// by its own camera (level11View).
bool inBathroom(int slot) {
    return players::alive(slot) && players::varOf<int32_t>(slot, addr::kPlayerArea) == level11::kBathroomArea;
}

bool otherInBathroom() {
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current && inBathroom(slot)) return true;
    return false;
}

void __cdecl waterOn(hook::Registers*) {
    if (players::anyOthers() && mem<int32_t>(addr::kPlayerArea) != level11::kBathroomArea)
        mem<int32_t>(level11::kWaterOn) = 0;
}

using WaterSurfaceFn = void(__cdecl*)(int nodes);
WaterSurfaceFn g_waterSurface = nullptr;
int g_waterNodes = 0;

void __cdecl waterSurface(int nodes) {
    g_waterNodes = nodes;
    g_waterSurface(nodes);
}

int __cdecl doorNear(const int32_t* point, const int32_t* player, int range) {
    const int atDoor = g_doorNear(point, player, range);
    if (atDoor && players::anyOthers() && otherInBathroom()) return 0;
    return atDoor;
}

bool installWater() {
    for (const hook::Code& call : level11::kWaterSurfaceCall)
        if (!hook::codeMatches(call, "level 11 water surface call")) return false;
    if (!hook::codeMatches(level11::kDoorNearCall, "level 11 doorway call")) return false;
    uintptr_t previous = 0;
    for (uintptr_t at : level11::kWaterSurfaceCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&waterSurface), &previous, "level 11 water surface"))
            return false;
        g_waterSurface = reinterpret_cast<WaterSurfaceFn>(previous);
    }
    if (!hook::redirectCall(level11::kDoorNearCallAt, reinterpret_cast<void*>(&doorNear), &previous,
                            "level 11 doorway"))
        return false;
    g_doorNear = reinterpret_cast<NearFn>(previous);
    return hook::installInline(level11::kWaterOnSet, &waterOn, "Level11WaterOn");
}

bool installCalls() {
    for (const hook::Code& call : level11::kWaterSoundCall)
        if (!hook::codeMatches(call, "level 11 water sound call")) return false;
    for (const hook::Code& call : level11::kStandTestCall)
        if (!hook::codeMatches(call, "level 11 stand test call")) return false;
    uintptr_t previous = 0;
    for (uintptr_t at : level11::kWaterSoundCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&waterSound), &previous, "level 11 water sound"))
            return false;
        g_startSound = reinterpret_cast<StartSoundFn>(previous);
    }
    for (uintptr_t at : level11::kStandTestCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&standTest), &previous, "level 11 stand test"))
            return false;
        g_objectFlags = reinterpret_cast<ObjectFlagsFn>(previous);
    }
    return true;
}

bool installCarry() {
    const hook::Patch32 patches[] = {{level11::kCarryRead, static_cast<uint32_t>(level11::kCarryTimer),
                                      reinterpret_cast<uint32_t>(&g_anyCarry)}};
    return hook::matches(patches, "level 11 carry timer") &&
           hook::installInline(level11::kScriptStart, &scriptStart, "Level11ScriptStart") && hook::apply(patches);
}

}  // namespace

void level11View() {
    if (players::anyOthers() && g_waterSurface) g_waterSurface(g_waterNodes);
}

bool installLevel11() {
    return installCalls() && installCarry() && installTurrets() && installWater() &&
           boss::installTalkWait(kBossTalk, "level 11 boss talk");
}

bool level11InZone(const uint8_t* creature, int slot) {
    const int32_t y = boss::playerY(slot);
    return !boss::isUpdate(creature, level11::kBossUpdate) || (y >= level11::kBossHitLow && y <= level11::kBossHitHigh);
}

}  // namespace ts2::levels
