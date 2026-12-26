// Level 1's own rules: its springs throw the player on them, and the tin
// robot fights a player in its zone.

#include "mod/levels/levels.hpp"

#include <array>
#include <cstdint>
#include <cstring>

#include "game/addresses/camera.hpp"
#include "game/levels/level1.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
using game::Player;
using players::g;
namespace addr = game::addr;
namespace level1 = game::addr::level1;

using ObjectFlagsFn = int(__cdecl*)(int object);

// The spring on object 3 in area 4 reads the player's own contacts: every
// player's were there, so player 1's run threw him when another player stood
// on it.
ObjectFlagsFn g_objectFlags = nullptr;

int __cdecl standTest(int object) { return players::ownObjectFlags(object, g_objectFlags(object)); }

// The spring on surface 8 in area 3 throws the player in kPlayer as its count
// passes 6, a count the frame's ticks advance in the run that advances area
// 3: it threw player 1 when another player air-stomped on it. It is for the
// player whose run starts the count, until the count is back at 0 (falling
// back to area 3's advancing run if its owner leaves area 3 after being
// thrown); at 0 for each player's own run, as for the game's one run.
//
// Like level 2's spring, it throws every player standing on the spring
// (kSpringSurface), each by the game's own throw in his own context: as the
// throw runs for the player in kPlayer, each other player there is marked,
// and his next run of the spring's code is given the count just before the
// throw and one tick, so the throw runs for him; the count is then put back.
int g_springOwner = -1;
int32_t g_springCountBefore = 0;
int32_t g_springTicks = 0;
std::array<bool, kMaxPlayers> g_throwPending{};
bool g_extraThrow = false;
int32_t g_countBeforeExtraThrow = 0;

void __cdecl springThrow(hook::Registers*) {
    if (g_extraThrow) return;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current && players::alive(slot) &&
            players::varOf<int32_t>(slot, addr::kPlayerSurface) == level1::kSpringSurface)
            g_throwPending[slot] = true;
}

void __cdecl springStart(hook::Registers*) {
    g_springCountBefore = mem<int32_t>(level1::kSpringCount);
    if (g_throwPending[g.current]) {
        g_throwPending[g.current] = false;
        if (players::alive(g.current)) {
            g_extraThrow = true;
            g_countBeforeExtraThrow = g_springCountBefore;
            mem<int32_t>(level1::kSpringCount) = level1::kSpringThrowCount;
            g_springTicks = 1;
            return;
        }
    }
    bool advances;
    if (g_springCountBefore == 0) {
        advances = players::ownScriptRun();
    } else if (players::has(g_springOwner) &&
               (players::sectionArea(g_springOwner, addr::kCameraArea) == level1::kSpringArea ||
                (g_springCountBefore > 0 && g_springCountBefore <= level1::kSpringThrowCount))) {
        advances = players::ownScriptRun() && g.current == g_springOwner;
    } else {
        advances = players::sectionAdvances(addr::kCameraArea);
    }
    g_springTicks = advances ? players::scriptFrameTicks() : 0;
}

void __cdecl springEnd(hook::Registers*) {
    if (g_extraThrow) {
        mem<int32_t>(level1::kSpringCount) = g_countBeforeExtraThrow;
        g_extraThrow = false;
        return;
    }
    const int32_t count = mem<int32_t>(level1::kSpringCount);
    if (count == 0) g_springOwner = -1;
    else if (g_springCountBefore == 0) g_springOwner = g.current;
}

template <typename T>
T field(const uint8_t* base, uint32_t offset) {
    return *reinterpret_cast<const T*>(base + offset);
}

int32_t sine(int32_t index) { return mem<int16_t>(addr::kSinTable + 2 * static_cast<uint32_t>(index)); }

// (at - home) >> 5, wrapping as the game's 32-bit sub and sar.
uint32_t fromHome(int32_t at, uint32_t home) {
    return static_cast<uint32_t>(static_cast<int32_t>(static_cast<uint32_t>(at) - home) >> 5);
}

// The boss's fight waits for the end of its talk.
constexpr boss::TalkWait kBossTalk = {level1::kBossTalkCall, level1::kBossTalkCallAt, level1::kBossStart,
                                      level1::kBossTalkTimerRead};

// The tin robot's update runs as its target player only, so only that player
// gets kRobotCameraFocus set during phase 2. Give it to every other living
// player who is also in the boss's zone (with the same y check as 0x416E20).
void __cdecl robotCamera(hook::Registers* registers) {
    if (!players::anyOthers() || mem<int32_t>(level1::kRobotPhase) != 2) return;
    const auto* creature = reinterpret_cast<const uint8_t*>(registers->esi);
    if (*reinterpret_cast<const int16_t*>(creature + addr::kCreatureState) == 7) return;
    const auto* pos = reinterpret_cast<const int32_t*>(creature);
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !players::alive(slot)) continue;
        const Player& p = players::varOf<Player>(slot, addr::kPlayer);
        if (static_cast<uint32_t>(p.y) <= level1::kRobotCameraMinY || !level1InZone(creature, slot)) continue;
        std::memcpy(&players::varOf<uint8_t>(slot, level1::kRobotCameraFocus), pos, 12);
    }
}

}  // namespace

bool installLevel1() {
    const auto ticks = static_cast<uint32_t>(addr::kFrameTicks);
    const auto ours = reinterpret_cast<uint32_t>(&g_springTicks);
    const hook::Patch32 patches[] = {
        {level1::kSpringTicksReads[0], ticks, ours},
        {level1::kSpringTicksReads[1], ticks, ours},
    };
    uintptr_t previous = 0;
    if (!hook::matches(patches, "level 1 spring ticks") ||
        !hook::codeMatches(level1::kStandTestCall, "level 1 stand test call") ||
        !hook::redirectCall(level1::kStandTestCallAt, reinterpret_cast<void*>(&standTest), &previous,
                            "level 1 stand test"))
        return false;
    g_objectFlags = reinterpret_cast<ObjectFlagsFn>(previous);
    return hook::installInline(level1::kSpringStart, &springStart, "Level1SpringStart") &&
           hook::installInline(level1::kSpringThrow, &springThrow, "Level1SpringThrow") &&
           hook::installInline(level1::kSpringEnd, &springEnd, "Level1SpringEnd") && hook::apply(patches) &&
           hook::installInline(level1::kRobotAfterZone, &robotCamera, "Level1RobotCamera") &&
           boss::installTalkWait(kBossTalk, "level 1 boss talk");
}

// The robot's zone test (0x416C55..0x416CF3) for player `slot`, in the game's
// 32-bit arithmetic.
bool level1InZone(const uint8_t* creature, int slot) {
    if (!boss::isUpdate(creature, level1::kRobotUpdate)) return true;
    const auto* def = field<const uint8_t*>(creature, addr::kCreatureDef);
    const int32_t angle = field<int16_t>(def, level1::kZoneAngle);
    const uint32_t s = static_cast<uint32_t>(sine(angle * 8) >> 2);
    const uint32_t c = static_cast<uint32_t>(sine((angle * 8 + 0x400) & 0xFFF) >> 2);
    const int32_t halfX = field<int16_t>(def, level1::kZoneHalfX) << 8;
    const int32_t halfZ = field<int16_t>(def, level1::kZoneHalfZ) << 8;
    const Player& player = players::varOf<Player>(slot, addr::kPlayer);
    const uint32_t dx = fromHome(player.x, field<uint32_t>(creature, level1::kHomeX));
    const uint32_t dz = fromHome(player.z, field<uint32_t>(creature, level1::kHomeZ));
    const uint32_t across = static_cast<uint32_t>((static_cast<int32_t>(c * dx - s * dz) >> 7) + halfX);
    const uint32_t along = static_cast<uint32_t>((static_cast<int32_t>(c * dz + s * dx) >> 7) + halfZ);
    return across < static_cast<uint32_t>(2 * halfX) && along < static_cast<uint32_t>(2 * halfZ);
}

}  // namespace ts2::levels
