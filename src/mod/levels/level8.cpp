// Level 8's own hooks: its boss fights once its talk is over, its lightning
// box strikes for the first player in it, and its claw machine's sound and
// cannon step once a frame, the cannon firing at any player near it.

#include "mod/levels/levels.hpp"

#include <cstdint>

#include "game/levels/level8.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
using game::Player;
namespace addr = game::addr;
namespace level8 = game::addr::level8;
using players::g;

// The boss's fight waits for the end of its talk.
constexpr boss::TalkWait kBossTalk = {level8::kBossTalkCall, level8::kBossTalkCallAt, level8::kBossStart,
                                      level8::kBossTalkTimerRead};

// The lightning box strikes by the frame's ticks near the player in kPlayer,
// in every run whose player is in it: only player 1's run had ticks, so it
// never struck another player alone in it, and every run added its beams.
// It runs once a frame, with the frame's ticks, in the run of the first
// player in the box.
using InBoxFn = int(__cdecl*)(const void* point, int minX, int maxX, int minZ, int maxZ);
InBoxFn g_inBox = nullptr;
int32_t g_lightningTicks = 0;

int __cdecl lightningBox(const void* point, int minX, int maxX, int minZ, int maxZ) {
    g_lightningTicks = 0;
    if (!players::anyOthers()) {
        g_lightningTicks = mem<int32_t>(addr::kFrameTicks);
        return g_inBox(point, minX, maxX, minZ, maxZ);
    }
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!players::alive(slot)) continue;
        const void* at = slot == g.current ? point : &players::varOf<Player>(slot, addr::kPlayer);
        if (!g_inBox(at, minX, maxX, minZ, maxZ)) continue;
        if (slot != g.current || !players::ownScriptRun()) return 0;
        g_lightningTicks = players::scriptFrameTicks();
        return 1;
    }
    return 0;
}

// The claw machine's motor sound plays once a frame, in the run that
// advances its section: every run in area 4 played it.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl clawSound(int sound, const void* at) {
    if (!players::anyOthers() || players::sectionAdvances(addr::kPlayerArea)) g_startSound(sound, at);
}

// The cannon steps along its path once a frame, in the run that advances its
// section: past its delay every run in area 2 stepped it.
void __cdecl cannonStep(hook::Registers* registers) {
    if (players::anyOthers() && !players::sectionAdvances(addr::kPlayerArea)) registers->eax &= ~0xFFu;
}

// The cannon fires at the player in kPlayer when he is near its new point.
// When the run's player is not, it fires as another player in its area who
// is, as the game fires at its one player.
using NearFn = int(__cdecl*)(const void* a, const void* b, int range);
NearFn g_near = nullptr;
int g_cannonFrom = -1;

int __cdecl cannonNear(const void* point, const void* player, int range) {
    if (g_near(point, player, range)) return 1;
    if (!players::anyOthers()) return 0;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !players::alive(slot)) continue;
        const Player& other = players::varOf<Player>(slot, addr::kPlayer);
        if (players::varOf<int32_t>(slot, addr::kPlayerArea) != level8::kCannonArea || other.x >= level8::kCannonMaxX ||
            !g_near(point, &other, range))
            continue;
        g_cannonFrom = g.current;
        players::switchTo(slot);
        return 1;
    }
    return 0;
}

void __cdecl cannonFired(hook::Registers*) {
    if (g_cannonFrom < 0) return;
    players::switchTo(g_cannonFrom);
    g_cannonFrom = -1;
}

bool installLightning() {
    const auto ours = reinterpret_cast<uint32_t>(&g_lightningTicks);
    const hook::Patch32 patches[] = {
        {level8::kLightningTicksRead, static_cast<uint32_t>(addr::kFrameTicks), ours},
    };
    uintptr_t previous = 0;
    if (!hook::codeMatches(level8::kLightningBoxCall, "level 8 lightning box call") ||
        !hook::matches(patches, "level 8 lightning ticks") ||
        !hook::redirectCall(level8::kLightningBoxCallAt, reinterpret_cast<void*>(&lightningBox), &previous,
                            "level 8 lightning box"))
        return false;
    g_inBox = reinterpret_cast<InBoxFn>(previous);
    return hook::apply(patches);
}

bool installClawAndCannon() {
    uintptr_t previous = 0;
    if (!hook::codeMatches(level8::kClawSoundCall, "level 8 claw sound call") ||
        !hook::redirectCall(level8::kClawSoundCallAt, reinterpret_cast<void*>(&clawSound), &previous,
                            "level 8 claw sound"))
        return false;
    g_startSound = reinterpret_cast<StartSoundFn>(previous);
    if (!hook::codeMatches(level8::kCannonNearCall, "level 8 cannon near call") ||
        !hook::redirectCall(level8::kCannonNearCallAt, reinterpret_cast<void*>(&cannonNear), &previous,
                            "level 8 cannon near"))
        return false;
    g_near = reinterpret_cast<NearFn>(previous);
    return hook::installInline(level8::kCannonStep, &cannonStep, "Level8CannonStep") &&
           hook::installInline(level8::kCannonFired, &cannonFired, "Level8CannonFired");
}

}  // namespace

bool installLevel8() {
    return boss::installTalkWait(kBossTalk, "level 8 boss talk") && installLightning() && installClawAndCannon();
}

bool level8InZone(const uint8_t* creature, int slot) {
    return !boss::isUpdate(creature, level8::kBossUpdate) ||
           players::varOf<int32_t>(slot, game::addr::kPlayerArea) == level8::kBossArea;
}

}  // namespace ts2::levels
