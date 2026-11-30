// Each player's copy of the game's variables (his context), the Buzz model
// nodes and the draw list.

#include "mod/players/shared.hpp"

#include <cstring>
#include <initializer_list>
#include <span>

#include "common/log.hpp"
#include "mod/creature_watch.hpp"

namespace ts2::players {
namespace {

using NodeSetFn = void(__cdecl*)(int node, int x, int y, int z);
using BonesFn = void(__cdecl*)(void** drawList);

constexpr int kNodeUnit = 0x1000;

hook::Hook<VoidFn> g_buildDrawList;
std::array<hook::Hook<NodeSetFn>, kNodeKinds> g_nodeSet;

int playerNodeIndex(int node) {
    for (int n = 0; n < kPlayerNodes; ++n)
        if (addr::kFirstPersonNodes[n] == node) return n;
    return -1;
}

void copyOut(std::array<uint8_t, contextSize()>& context) {
    uint8_t* to = context.data();
    for (const auto& blocks : {std::span<const addr::Block>(addr::kPlayerState), g.levelVars})
        for (const addr::Block& b : blocks) {
            std::memcpy(to, reinterpret_cast<const void*>(b.at), b.size);
            to += b.size;
        }
}

void copyIn(const std::array<uint8_t, contextSize()>& context) {
    const uint8_t* from = context.data();
    for (const auto& blocks : {std::span<const addr::Block>(addr::kPlayerState), g.levelVars})
        for (const addr::Block& b : blocks) {
            std::memcpy(reinterpret_cast<void*>(b.at), from, b.size);
            from += b.size;
        }
}

NamedNode* namedNode(int node) {
    Scene* scene = mem<Scene*>(addr::kScene);
    if (!scene || !scene->nodes || node < 0 || node >= scene->nodeCount) return nullptr;
    return &scene->nodes[node];
}

// Sets the model nodes to what player `slot`'s code last set on them. Seen
// from outside, by another player, his first-person arms stay hidden.
void applyNodes(int slot, bool fromOutside = false) {
    if (slot == g.nodesOf && fromOutside == g.nodesSeenFromOutside) return;
    g.nodesOf = slot;
    g.nodesSeenFromOutside = fromOutside;
    g.applyingNodes = true;
    for (int kind = 0; kind < kNodeKinds; ++kind)
        for (int n = 0; n < kPlayerNodes; ++n) {
            const NodeValue& v = g.nodes[slot][kind][n];
            if (v.set) g_nodeSet[kind].original(addr::kFirstPersonNodes[n], v.x, v.y, v.z);
        }
    if (fromOutside)
        for (int node : addr::kFirstPersonNodes) g_nodeSet[kNodeScale].original(node, 0, 0, 0);
    g.applyingNodes = false;
}

// Remembers what the current player's code sets on a node. A player who has
// set nothing on it keeps the node as it was: the model's own rotation, and
// its own scale or hidden. A position has no such value and stays shared
// until he sets one.
void recordNode(NodeKind kind, int node, int x, int y, int z) {
    const int index = playerNodeIndex(node);
    if (g.applyingNodes || index < 0) return;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        NodeValue& other = g.nodes[slot][kind][index];
        if (slot == g.current || other.set || kind == kNodePosition) continue;
        const NamedNode* named = namedNode(node);
        if (!named || !named->joint) continue;
        const bool hidden = *reinterpret_cast<const uint32_t*>(named->joint + kJointHidden) & 1;
        const int unit = kind == kNodeScale && !hidden ? kNodeUnit : 0;
        other = {true, unit, unit, unit};
    }
    g.nodes[g.current][kind][index] = {true, x, y, z};
}

template <NodeKind Kind>
void __cdecl nodeSet(int node, int x, int y, int z) {
    creaturewatch::nodeSet(Kind, node, x, y, z, TS2_RETURN_ADDRESS());
    recordNode(Kind, node, x, y, z);
    g_nodeSet[Kind].original(node, x, y, z);
}

// The game does not draw a player in first person. The others should see
// him, so his object is marked visible for as long as he is not current.
void showInFirstPerson(int slot) {
    uint16_t flags;
    int32_t mode;
    std::memcpy(&flags, inContext(slot, addr::kPlayerFlags), sizeof flags);
    std::memcpy(&mode, inContext(slot, addr::kCameraMode), sizeof mode);
    g.shown[slot] = mode != 0 && !(flags & addr::kCreatureInView);
    if (!g.shown[slot]) return;
    flags |= addr::kCreatureInView;
    std::memcpy(inContext(slot, addr::kPlayerFlags), &flags, sizeof flags);
}

// Returns the player whose Buzz a draw list entry is, or -1.
int playerOfObject(const void* object) {
    if (object == reinterpret_cast<const void*>(addr::kPlayer)) return g.current;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current && has(slot) && object == inContext(slot, addr::kPlayer)) return slot;
    return -1;
}

// The bone builder is about to pose a draw list entry: a Buzz is posed with
// his own player's node values.
void __cdecl boneEntry(hook::Registers* registers) {
    if (!anyOthers()) return;
    const int slot = playerOfObject(*reinterpret_cast<void**>(registers->edi));
    if (slot >= 0) applyNodes(slot, slot != g.current);
}

void __cdecl buildDrawList() {
    g_buildDrawList.original();
    const auto& list = mem<void* [addr::kDrawListSize]>(addr::kDrawList);
    int n = 0;
    while (n < addr::kDrawListSize && list[n] && list[n] != reinterpret_cast<void*>(addr::kPlayer)) ++n;
    g.listCreatures = n < addr::kDrawListSize && list[n] ? n : -1;
    g.listOthers = 0;
    writeDrawListPlayers();
}

}  // namespace

State g;

bool has(int slot) { return slot == 0 || (slot > 0 && slot < kMaxPlayers && g.valid[slot]); }

// Returns whether any player past the first has a Buzz.
bool anyOthers() {
    for (int slot = 1; slot < kMaxPlayers; ++slot)
        if (g.valid[slot]) return true;
    return false;
}

// Returns where a game variable of player `slot` is kept in his context.
uint8_t* inContext(int slot, uintptr_t address) {
    uint8_t* at = g.contexts[slot].data();
    for (const auto& blocks : {std::span<const addr::Block>(addr::kPlayerState), g.levelVars})
        for (const addr::Block& b : blocks) {
            if (address >= b.at && address < b.at + b.size) return at + (address - b.at);
            at += b.size;
        }
    return nullptr;
}

void switchTo(int slot) {
    if (slot == g.current) return;
    copyOut(g.contexts[g.current]);
    showInFirstPerson(g.current);
    copyIn(g.contexts[slot]);
    if (g.shown[slot]) mem<uint16_t>(addr::kPlayerFlags) &= static_cast<uint16_t>(~addr::kCreatureInView);
    g.shown[slot] = false;
    g.current = slot;
    creaturewatch::setPlayer(slot);
    applyNodes(slot);
}

// The game reads Buzz's hands and head from his model's joints, which hold
// the pose of the Buzz built last. Builds the current player's.
void buildCurrentJoints() {
    void* list[] = {reinterpret_cast<void*>(addr::kPlayer), nullptr};
    void** const drawList = mem<void**>(addr::kBoneDrawList);
    game_fn<BonesFn>(addr::fn::BuildCreatureBones)(list);
    mem<void**>(addr::kBoneDrawList) = drawList;
}

// Rewrites the players at the end of the draw list: the Buzzes that are not
// current from their contexts, then the game's player object, which the bone
// code expects last.
void writeDrawListPlayers() {
    if (g.listCreatures < 0) return;
    auto& list = mem<void* [addr::kDrawListSize]>(addr::kDrawList);
    if (list[g.listCreatures + g.listOthers] != reinterpret_cast<void*>(addr::kPlayer)) return;

    int n = g.listCreatures, others = 0;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !has(slot) || g.watching[slot]) continue;
        if (n + 2 >= addr::kDrawListSize) {
            if (!g.loggedListFull) TS2_LOG_WARN("draw list full (%d creatures): a Buzz is not drawn", g.listCreatures);
            g.loggedListFull = true;
            break;
        }
        list[n++] = inContext(slot, addr::kPlayer);
        ++others;
    }
    list[n++] = reinterpret_cast<void*>(addr::kPlayer);
    list[n] = nullptr;
    g.listOthers = others;
}

// Returns the camera of player `slot`, wherever his state is.
const Camera* cameraOf(int slot) {
    return slot == g.current ? &mem<Camera>(addr::kCamera)
                             : reinterpret_cast<const Camera*>(inContext(slot, addr::kCamera));
}

// Returns the camera nearest to a place, of the players who have a Buzz.
const Camera* nearestCamera(int32_t x, int32_t y, int32_t z) {
    const Camera* nearest = &mem<Camera>(addr::kCamera);
    double best = -1;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!has(slot)) continue;
        const Camera* camera = cameraOf(slot);
        const double dx = static_cast<double>(camera->x) - x, dy = static_cast<double>(camera->y) - y,
                     dz = static_cast<double>(camera->z) - z;
        const double distance = dx * dx + dy * dy + dz * dz;
        if (best < 0 || distance < best) {
            best = distance;
            nearest = camera;
        }
    }
    return nearest;
}

// Makes player `slot` a copy of the current player, without his particles.
void createContext(int slot) {
    copyOut(g.contexts[slot]);
    for (const addr::Handle& h : addr::kPlayerHandles) std::memcpy(inContext(slot, h.at), &h.none, sizeof h.none);
    g.contacts[slot] = {};
    g.contactsKnown[slot] = true;
    g.nodes[slot] = g.nodes[g.current];
    g.valid[slot] = true;
    TS2_LOG_INFO("player %d: Buzz created", slot + 1);
}

void dropContexts() {
    // kLevel is set before LevelStart, which reads it (0x414746).
    const levels::Level* level = levels::findLevel(mem<int32_t>(addr::kLevel));
    g.levelVars = level ? level->playerVars : std::span<const addr::Block>{};
    g.levelView = level ? level->view : nullptr;
    g.levelZone = level ? level->inZone : nullptr;
    for (int slot = 1; slot < kMaxPlayers; ++slot) g.valid[slot] = g.shown[slot] = g.roomsKnown[slot] = false;
    g.contactsKnown.fill(false);
    g.areaKnown.fill(false);
    g.backdropKnown.fill(false);
    g.creatureInViewKnown.fill(false);
    g.moving = {};
    g.lastHitter = -1;
    forgetBossBars();
    forgetVisor();
    g.talker = {};
    g.eventOwner = {};
    g.menuOpen = {};
    g.dying = {};
    g.watching = {};
    g.respawnHold = {};
    g.sharedHold = true;
}

bool installContext() {
    return hook::installInline(addr::kBoneLoop, &boneEntry, "BoneLoop") &&
           g_nodeSet[kNodeScale].install(addr::fn::NodeSetScale, &nodeSet<kNodeScale>, "NodeSetScale") &&
           g_nodeSet[kNodeRotation].install(addr::fn::NodeSetRotation, &nodeSet<kNodeRotation>, "NodeSetRotation") &&
           g_nodeSet[kNodePosition].install(addr::fn::NodeSetPosition, &nodeSet<kNodePosition>, "NodeSetPosition") &&
           g_buildDrawList.install(addr::fn::BuildDrawList, &buildDrawList, "BuildDrawList");
}

}  // namespace ts2::players
