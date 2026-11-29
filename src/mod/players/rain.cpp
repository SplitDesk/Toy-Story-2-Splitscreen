// The rain's streaks, each player's own: made around his camera and drawn in
// his view.

#include "mod/players/shared.hpp"

namespace ts2::players {
namespace {

using RainFn = void(__cdecl*)(int rate, int speed, int kind);
RainFn g_rain = nullptr;

// The streak tables of the players past the first; player 1 has the game's.
struct RainPool {
    std::array<uint8_t, addr::kRainTableSize> table{};
    int32_t spawn = 0;
};
std::array<RainPool, kMaxPlayers> g_pools;
// The player whose table is in kRainTable, and the game's own while another's is.
int g_poolIn = 0;
uintptr_t g_gameTable = 0;
int32_t g_gameSpawn = 0;

// Puts player `slot`'s streaks in kRainTable and kRainSpawn.
void usePool(int slot) {
    if (slot == g_poolIn) return;
    uintptr_t& table = mem<uintptr_t>(addr::kRainTable);
    int32_t& spawn = mem<int32_t>(addr::kRainSpawn);
    if (g_poolIn == 0) {
        g_gameTable = table;
        g_gameSpawn = spawn;
    } else {
        g_pools[g_poolIn].spawn = spawn;
    }
    if (slot == 0) {
        table = g_gameTable;
        spawn = g_gameSpawn;
    } else {
        table = reinterpret_cast<uintptr_t>(g_pools[slot].table.data());
        spawn = g_pools[slot].spawn;
    }
    g_poolIn = slot;
}

// The level script's rain: once a frame for each player, in his own run, with
// the frame's ticks and his own streaks. His run has set the view camera to
// his (runPlayer), so his streaks are made around him. It rained only around
// player 1: the other runs had no ticks, and the streaks of player 1's run
// are made around his camera.
void __cdecl rain(int rate, int speed, int kind) {
    if (!ownScriptRun()) return;
    if (g.current == 0) return g_rain(rate, speed, kind);
    if (mem<uintptr_t>(addr::kRainTable) == 0) return;
    int32_t& ticks = mem<int32_t>(addr::kFrameTicks);
    const int32_t runTicks = ticks;
    ticks = scriptFrameTicks();
    usePool(g.current);
    g_rain(rate, speed, kind);
    usePool(0);
    ticks = runTicks;
}

}  // namespace

void showRain(int slot) {
    if (g_poolIn != 0 || mem<uintptr_t>(addr::kRainTable) != 0) usePool(slot);
}

void forgetRain() {
    g_pools = {};
    g_poolIn = 0;
}

bool installRain() {
    for (const hook::Code& call : addr::kRainCall)
        if (!hook::codeMatches(call, "Rain call")) return false;
    for (uintptr_t at : addr::kRainCalls) {
        uintptr_t previous = 0;
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&rain), &previous, "Rain")) return false;
        g_rain = reinterpret_cast<RainFn>(previous);
    }
    return true;
}

}  // namespace ts2::players
