#include "mod/creature_watch.hpp"

#include <array>
#include <cstdint>

#include "common/log.hpp"
#include "game/addresses.hpp"
#include "game/engine.hpp"
#include "hook/hook.hpp"

namespace ts2::creaturewatch {
namespace {

using namespace game;

using CreatureHitFn = void(__cdecl*)(uint8_t* creature, int angle, int kind);
using CreatureEventFn = void(__cdecl*)(uint8_t* creature, int event);
using LevelScriptFn = void(__cdecl*)(int level);

constexpr int kNodeKinds = 3;
constexpr int kMaxNodes = 256;
constexpr const char* kNodeKind[kNodeKinds] = {"scale", "rotation", "position"};

// A model node the level script sets.
struct Node {
    bool seen = false, moving = false;
    int x = 0, y = 0, z = 0;
    uint32_t changed = 0;
};

constexpr int kMaxLines = 20000;

// The fields compared each frame.
struct Fields {
    int16_t state, type, f70, f7c, health;
    uint32_t def;
    uint8_t defFlags;
    bool active;
    bool operator==(const Fields&) const = default;
};

hook::Hook<CreatureHitFn> g_creatureHit;
hook::Hook<CreatureEventFn> g_creatureEvent;
hook::Hook<LevelScriptFn> g_levelScript;

struct State {
    bool on = false;
    int player = 0;
    uint32_t frame = 0;
    int lines = 0;
    std::array<Fields, addr::kCreatureRecordCount> last{};
    std::array<int8_t, addr::kCreatureRecordCount> updatedAs{};
    // Creatures hit at least once, whose definition is watched too.
    std::array<bool, addr::kCreatureRecordCount> hit{};
    bool inScript = false;
    std::array<std::array<Node, kMaxNodes>, kNodeKinds> nodes{};
};
State g;

bool logLine() {
    if (g.lines >= kMaxLines) return false;
    if (++g.lines == kMaxLines) TS2_LOG_INFO("creature watch: line limit reached");
    return true;
}

uint8_t* record(int index) {
    return reinterpret_cast<uint8_t*>(addr::kCreatureRecords + index * addr::kCreatureRecordSize);
}

int indexOf(const uint8_t* creature) {
    const auto offset = reinterpret_cast<uintptr_t>(creature) - addr::kCreatureRecords;
    if (offset >= addr::kCreatureRecordCount * addr::kCreatureRecordSize) return -1;
    return static_cast<int>(offset / addr::kCreatureRecordSize);
}

uint32_t defOf(const uint8_t* creature) {
    return *reinterpret_cast<const uint32_t*>(creature + addr::kCreatureDef);
}

uint8_t defFlagsOf(const uint8_t* creature) {
    const uint32_t def = defOf(creature);
    return def ? *reinterpret_cast<const uint8_t*>(def + addr::kDefFlags) : 0;
}

Fields fieldsOf(const uint8_t* creature, bool active) {
    return {*reinterpret_cast<const int16_t*>(creature + addr::kCreatureState),
            *reinterpret_cast<const int16_t*>(creature + addr::kCreatureType),
            *reinterpret_cast<const int16_t*>(creature + 0x70), *reinterpret_cast<const int16_t*>(creature + 0x7C),
            *reinterpret_cast<const int16_t*>(creature + addr::kCreatureHealth), defOf(creature),
            defFlagsOf(creature), active};
}

// Logs where `creature` and the player whose code runs are, the creature's
// flags (kCreatureFlags), the type (+0x0C) and script (+0x0D) bytes of its
// definition, and its animation (+0x74).
void logPlace(const uint8_t* creature) {
    const auto* at = reinterpret_cast<const int32_t*>(creature);
    const Player& player = mem<Player>(addr::kPlayer);
    const auto* def = reinterpret_cast<const uint8_t*>(defOf(creature));
    if (logLine())
        TS2_LOG_INFO("creature watch %u: creature %d at (%d, %d, %d), player %d at (%d, %d, %d), flags 0x%04X, "
                     "def type %d script %d, animation 0x%08X",
                     g.frame, indexOf(creature), at[0], at[1], at[2], g.player + 1, player.x, player.y, player.z,
                     *reinterpret_cast<const uint16_t*>(creature + addr::kCreatureFlags), def ? def[0x0C] : -1,
                     def ? def[0x0D] : -1, *reinterpret_cast<const uint32_t*>(creature + 0x74));
}

void __cdecl creatureHit(uint8_t* creature, int angle, int kind) {
    if (const int index = indexOf(creature); index >= 0) g.hit[index] = true;
    const Fields before = fieldsOf(creature, true);
    g_creatureHit.original(creature, angle, kind);
    const Fields after = fieldsOf(creature, true);
    if (logLine())
        TS2_LOG_INFO("creature watch %u: player %d hits creature %d (kind %d): state %d -> %d, type %d -> %d, "
                     "+0x70 %d -> %d, +0x7C %d -> %d, health %d -> %d, def 0x%08X flags 0x%02X",
                     g.frame, g.player + 1, indexOf(creature), kind, before.state, after.state, before.type,
                     after.type, before.f70, after.f70, before.f7c, after.f7c, before.health, after.health,
                     before.def, before.defFlags);
    logPlace(creature);
}

void __cdecl creatureEvent(uint8_t* creature, int event) {
    const Fields before = fieldsOf(creature, true);
    g_creatureEvent.original(creature, event);
    const Fields after = fieldsOf(creature, true);
    if (logLine())
        TS2_LOG_INFO("creature watch %u: player %d raises event %d on creature %d: state %d -> %d, type %d -> %d, "
                     "health %d -> %d",
                     g.frame, g.player + 1, event, indexOf(creature), before.state, after.state, before.type,
                     after.type, before.health, after.health);
}

void __cdecl levelScript(int level) {
    g.inScript = true;
    g_levelScript.original(level);
    g.inScript = false;
}

}  // namespace

void nodeSet(int kind, int node, int x, int y, int z, uintptr_t site) {
    if (!g.on || !g.inScript || kind < 0 || kind >= kNodeKinds || node < 0 || node >= kMaxNodes) return;
    Node& n = g.nodes[kind][node];
    const bool same = n.seen && n.x == x && n.y == y && n.z == z;
    if (!same && n.seen && !n.moving && logLine())
        TS2_LOG_INFO("creature watch %u: player %d's level script starts changing node %d %s from (%d, %d, %d), "
                     "by the code before 0x%08X",
                     g.frame, g.player + 1, node, kNodeKind[kind], n.x, n.y, n.z, static_cast<unsigned>(site));
    if (!same) {
        n.moving = n.seen;
        n.changed = g.frame;
    }
    n.seen = true;
    n.x = x;
    n.y = y;
    n.z = z;
}

bool install() {
    g.on = true;
    TS2_LOG_WARN("creature watch on");
    return g_creatureHit.install(addr::fn::CreatureHit, &creatureHit, "CreatureHit") &&
           g_creatureEvent.install(addr::fn::CreatureEvent, &creatureEvent, "CreatureEvent") &&
           g_levelScript.install(addr::fn::LevelScript, &levelScript, "LevelScript");
}

void updatedAs(const void* creature, int player) {
    if (!g.on) return;
    const int index = indexOf(static_cast<const uint8_t*>(creature));
    if (index < 0 || g.updatedAs[index] == player) return;
    g.updatedAs[index] = static_cast<int8_t>(player);
    if (logLine())
        TS2_LOG_INFO("creature watch %u: creature %d now updates as player %d", g.frame, index, player + 1);
}

void setPlayer(int player) {
    g.player = player;
}

void frame(int currentPlayer) {
    if (!g.on) return;
    ++g.frame;
    g.player = currentPlayer;
    std::array<bool, addr::kCreatureRecordCount> active{};
    for (auto* const* list = reinterpret_cast<uint8_t* const*>(addr::kCreatures); *list; ++list) {
        const int index = indexOf(*list);
        if (index >= 0) active[index] = true;
    }
    for (int kind = 0; kind < kNodeKinds; ++kind)
        for (int node = 0; node < kMaxNodes; ++node) {
            Node& n = g.nodes[kind][node];
            if (!n.moving || n.changed + 1 >= g.frame) continue;
            n.moving = false;
            if (logLine())
                TS2_LOG_INFO("creature watch %u: node %d %s stops at (%d, %d, %d)", g.frame, node, kNodeKind[kind],
                             n.x, n.y, n.z);
        }
    for (int i = 0; i < addr::kCreatureRecordCount; ++i) {
        Fields now = fieldsOf(record(i), active[i]);
        if (!g.hit[i]) now.def = now.defFlags = 0;
        const Fields& was = g.last[i];
        if (now != was && g.frame > 1 && logLine())
            TS2_LOG_INFO("creature watch %u: creature %d %s, state %d -> %d, type %d -> %d, +0x70 %d -> %d, "
                         "+0x7C %d -> %d, health %d -> %d, def 0x%08X -> 0x%08X, flags 0x%02X -> 0x%02X",
                         g.frame, i, now.active == was.active ? "" : (now.active ? "active" : "inactive"), was.state,
                         now.state, was.type, now.type, was.f70, now.f70, was.f7c, now.f7c, was.health, now.health,
                         was.def, now.def, was.defFlags, now.defFlags);
        g.last[i] = now;
    }
}

}  // namespace ts2::creaturewatch
