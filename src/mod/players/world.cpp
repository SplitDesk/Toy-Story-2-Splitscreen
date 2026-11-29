// The level's things the players share: the movable collision objects, the
// pushable blocks, the tilting objects and the creatures.

#include "mod/players/shared.hpp"

#include <algorithm>
#include <array>
#include <cstring>

#include "mod/creature_watch.hpp"

namespace ts2::players {
namespace {

using CreatureFn = void(__cdecl*)(uint8_t* creature);
using ShowTokenFn = void(__cdecl*)(int token, int noCamera);
using TiltObjectFn = int(__cdecl*)(int object, int node, int angle, int a4, int min, int max, int speed);

hook::Hook<PlayerFn> g_playerUpdate;
hook::Hook<CreatureFn> g_creatureUpdate;
hook::Hook<TiltObjectFn> g_tiltObject;
hook::Hook<SetViewCameraFn> g_creatureVisibility;
hook::Hook<ShowTokenFn> g_showToken;

// The camera WorldUpdate measures the creature it is looking at from.
int32_t g_activationY = 0, g_activationZ = 0;

constexpr uint8_t kContactFlags = addr::kObjectTouched | addr::kObjectStoodOn | addr::kObjectCarries;

uint8_t* collisionObject(int index) {
    return reinterpret_cast<uint8_t*>(addr::kCollisionObjects + index * addr::kCollisionEntrySize);
}

void saveContacts(int slot) {
    for (int i = 0; i < addr::kCollisionObjectCount; ++i) {
        const uint8_t* object = collisionObject(i);
        g.contacts[slot][i] = {static_cast<uint8_t>(object[addr::kObjectFlags] & kContactFlags),
                               *reinterpret_cast<const uint32_t*>(object + addr::kObjectContact)};
    }
    g.contactsKnown[slot] = true;
}

// Puts every player's contacts in the movable collision objects, so the
// level's code sees each object touched or stood on by any player. The
// contact is that of the first player standing on the object, else of the
// first who has one: code that finds kObjectStoodOn reads the contact
// (0x4885A0 returns it + 0x20; level 7 reads its +0x22 at 0x421AB7 and
// 0x421C8B), and a contact of 0 from a player only touching the object
// crashed there (test log 2026-11-24: eax 0x20 at 0x421C8B).
void showAllContacts() {
    for (int i = 0; i < addr::kCollisionObjectCount; ++i) {
        uint8_t* object = collisionObject(i);
        uint8_t flags = 0;
        uint32_t contact = 0;
        bool contactStands = false;
        for (int slot = 0; slot < kMaxPlayers; ++slot) {
            if (!g.contactsKnown[slot] || (slot != 0 && !g.valid[slot])) continue;
            const ObjectContact& c = g.contacts[slot][i];
            flags |= c.flags;
            if (c.contact == 0) continue;
            const bool stands = (c.flags & addr::kObjectStoodOn) != 0;
            if (contact == 0 || (stands && !contactStands)) {
                contact = c.contact;
                contactStands = stands;
            }
        }
        if (!flags) continue;
        object[addr::kObjectFlags] = static_cast<uint8_t>((object[addr::kObjectFlags] & ~kContactFlags) | flags);
        *reinterpret_cast<uint32_t*>(object + addr::kObjectContact) = contact;
    }
}

void loadContacts(int slot) {
    for (int i = 0; i < addr::kCollisionObjectCount; ++i) {
        uint8_t* object = collisionObject(i);
        const ObjectContact& c = g.contacts[slot][i];
        object[addr::kObjectFlags] = static_cast<uint8_t>((object[addr::kObjectFlags] & ~kContactFlags) | c.flags);
        *reinterpret_cast<uint32_t*>(object + addr::kObjectContact) = c.contact;
    }
}

void readInstance(const int32_t* instance, std::array<int32_t, kInstanceMovedCount>& to) {
    for (size_t i = 0; i < kInstanceMovedCount; ++i) to[i] = instance[addr::kInstanceMoved[i] / sizeof(int32_t)];
}

void writeInstance(int32_t* instance, const std::array<int32_t, kInstanceMovedCount>& from) {
    for (size_t i = 0; i < kInstanceMovedCount; ++i) instance[addr::kInstanceMoved[i] / sizeof(int32_t)] = from[i];
}

void readRotation(const int16_t* rotation, std::array<int16_t, 3>& to) {
    for (size_t i = 0; i < to.size(); ++i) to[i] = rotation[i];
}

void writeRotation(int16_t* rotation, const std::array<int16_t, 3>& from) {
    for (size_t i = 0; i < from.size(); ++i) rotation[i] = from[i];
}

// Before a pass, puts the objects an earlier pass of the round moved back
// where the round began, so this pass moves them as a lone player's would.
void beforePass() {
    for (MovingObject& m : g.moving) {
        if (!m.moved) continue;
        if (m.instance) writeInstance(m.instance, m.start);
        if (m.rotation) writeRotation(m.rotation, m.turnStart);
    }
}

// After a pass, keeps its move of an object not moved before in the round,
// and gives an object the pass did not move the round's move back.
void afterPass() {
    for (MovingObject& m : g.moving) {
        if (!m.instance && !m.rotation) continue;
        std::array<int32_t, kInstanceMovedCount> current = m.start;
        std::array<int16_t, 3> turn = m.turnStart;
        if (m.instance) readInstance(m.instance, current);
        if (m.rotation) readRotation(m.rotation, turn);
        if (current == m.start && turn == m.turnStart) {
            if (!m.moved) continue;
            if (m.instance) writeInstance(m.instance, m.now);
            if (m.rotation) writeRotation(m.rotation, m.turnNow);
        } else {
            m.moved = true;
            m.now = current;
            m.turnNow = turn;
        }
    }
}

// WorldUpdate has loaded the camera's x to measure a creature from. With
// several players the creature is measured from the camera nearest to it, so
// creatures are active around every player.
void __cdecl activationCamera(hook::Registers* registers) {
    const int32_t* creature = reinterpret_cast<const int32_t*>(registers->ebp);
    const Camera* nearest = nearestCamera(creature[0], creature[1], creature[2]);
    registers->eax = static_cast<uint32_t>(nearest->x);
    g_activationY = nearest->y;
    g_activationZ = nearest->z;
}

int creatureRecord(const uint8_t* creature) {
    const uintptr_t offset = reinterpret_cast<uintptr_t>(creature) - addr::kCreatureRecords;
    if (offset >= addr::kCreatureRecordCount * addr::kCreatureRecordSize || offset % addr::kCreatureRecordSize != 0)
        return -1;
    return static_cast<int>(offset / addr::kCreatureRecordSize);
}

// Keeps which creatures are in player `slot`'s own view.
void keepInView(int slot, uint8_t* const* creatures, int count) {
    g.creatureInView[slot] = {};
    for (int n = 0; n < count; ++n)
        if (const int index = creatureRecord(creatures[n]); index >= 0)
            g.creatureInView[slot][index] =
                (*reinterpret_cast<const uint16_t*>(creatures[n] + addr::kCreatureFlags) & addr::kCreatureInView) != 0;
    g.creatureInViewKnown[slot] = true;
}

// The game marks the active creatures in view, or in a room that is not
// drawn, for its one camera. With several players a creature is in view when
// any player sees it and its room is hidden when no player's view has it.
// Each player's own view is kept for his first-person aim (aimFlags).
void __cdecl creatureVisibility(const Camera* camera) {
    g_creatureVisibility.original(camera);
    if (!anyOthers()) return;

    constexpr uint16_t kMarks = addr::kCreatureInView | addr::kCreatureRoomHidden;
    auto flagsOf = [](uint8_t* creature) -> uint16_t& {
        return *reinterpret_cast<uint16_t*>(creature + addr::kCreatureFlags);
    };
    uint8_t** const creatures = &mem<uint8_t*>(addr::kCreatures);
    std::array<uint16_t, addr::kDrawListSize> marks{};
    int count = 0;
    for (; count < addr::kDrawListSize && creatures[count]; ++count) marks[count] = flagsOf(creatures[count]) & kMarks;
    keepInView(g.current, creatures, count);
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current) g.creatureInViewKnown[slot] = false;

    auto& rooms = mem<int8_t[addr::kRoomCount]>(addr::kRoomVisible);
    std::array<int8_t, addr::kRoomCount> ownRooms;
    std::memcpy(ownRooms.data(), rooms, sizeof rooms);
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !has(slot) || !g.roomsKnown[slot]) continue;
        std::memcpy(rooms, g.rooms[slot].data(), sizeof rooms);
        game_fn<SetViewCameraFn>(addr::fn::SetViewCamera)(cameraOf(slot));
        g_creatureVisibility.original(cameraOf(slot));
        keepInView(slot, creatures, count);
        for (int n = 0; n < count; ++n) {
            const uint16_t seen = flagsOf(creatures[n]) & kMarks;
            marks[n] = static_cast<uint16_t>((marks[n] | seen) & addr::kCreatureInView) |
                       static_cast<uint16_t>(marks[n] & seen & addr::kCreatureRoomHidden);
        }
    }
    std::memcpy(rooms, ownRooms.data(), sizeof rooms);
    game_fn<SetViewCameraFn>(addr::fn::SetViewCamera)(&mem<Camera>(addr::kCamera));
    for (int n = 0; n < count; ++n)
        flagsOf(creatures[n]) = static_cast<uint16_t>((flagsOf(creatures[n]) & ~kMarks) | marks[n]);
}

// First-person aim takes its targets from the creatures in view, which are
// those any player sees: the player in kPlayer takes only those in his own
// view, as with one player.
void __cdecl aimFlags(hook::Registers* registers) {
    if (!anyOthers() || !g.creatureInViewKnown[g.current]) return;
    const int index = creatureRecord(reinterpret_cast<const uint8_t*>(registers->esi));
    if (index < 0) return;
    registers->eax = (registers->eax & ~uint32_t{addr::kCreatureInView}) |
                     (g.creatureInView[g.current][index] ? uint32_t{addr::kCreatureInView} : 0u);
}

// A player's collision pass reads the flags his own last pass left in the
// movable collision objects (kContactFlags), and rewrites them. During his
// PlayerUpdate the objects hold his own; the rest of the time, every player's.
void __cdecl playerUpdate(Player* player) {
    if (g.watching[g.current]) return;
    const bool others = anyOthers();
    if (others) {
        if (g.contactsKnown[g.current]) loadContacts(g.current);
        beforePass();
    }
    g_playerUpdate.original(player);
    saveContacts(g.current);
    if (others) {
        afterPass();
        showAllContacts();
    }
}

// Returns the living player nearest to `creature` of those `in` accepts (all
// when null), the first on a tie; -1 when there is none.
int nearestOf(const uint8_t* creature, bool (*in)(const uint8_t* creature, int slot)) {
    const auto* at = reinterpret_cast<const int32_t*>(creature);
    int nearest = -1;
    int64_t best = INT64_MAX;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!has(slot) || g.watching[slot] || g.dying[slot] != 0) continue;
        if (varOf<int16_t>(slot, addr::kPlayerHealth) < 0) continue;
        if (in && !in(creature, slot)) continue;
        const Player& p = varOf<Player>(slot, addr::kPlayer);
        const int64_t dx = p.x - at[0], dy = p.y - at[1], dz = p.z - at[2];
        const int64_t d = dx * dx + dy * dy + dz * dz;
        if (d < best) {
            best = d;
            nearest = slot;
        }
    }
    return nearest;
}

// The player a creature's update runs as: the nearest living player in its
// zone, for a creature that fights only there (Level::inZone, as the one
// player of the game, who stops it by leaving); else the nearest.
int creatureTarget(const uint8_t* creature) {
    const int inZone = g.levelZone ? nearestOf(creature, g.levelZone) : -1;
    return inZone >= 0 ? inZone : nearestPlayer(creature);
}

// A boss whose own update shows its health bar shows it to the player the
// update runs as: the bar is shown as well to every other player in the same
// area (kPlayerArea), as the boss tests one player's place (level 7: its
// kCameraArea 4; level 11: kCameraArea 2 and y below 0x22405).
void shareBossBar(int slot) {
    if (varOf<int16_t>(slot, addr::kBossBarTimer) != addr::kBossBarShow) return;
    const int32_t area = varOf<int32_t>(slot, addr::kPlayerArea);
    for (int other = 0; other < kMaxPlayers; ++other)
        if (other != slot && alive(other) && varOf<int32_t>(other, addr::kPlayerArea) == area)
            varOf<int16_t>(other, addr::kBossBarTimer) = addr::kBossBarShow;
}

// Each creature's update measures, chases, hurts and reacts to the player in
// kPlayer. It runs in the context of the player creatureTarget picks, or of
// the owner of the active event the creature is in (the race car is stopped
// by its racer only, 0x52F2F8). Some updates also read kCameraArea,
// the area of the view drawn last (level 7's boss, type 26, 0x420AF0: it
// fires at 0x420B4F and shows its health bar at 0x420EA4 only in area 4);
// they read that player's camera area, as the game's one camera's.
void __cdecl creatureUpdate(uint8_t* creature) {
    if (g.current != 0 || !anyOthers()) {
        creaturewatch::updatedAs(creature, g.current);
        g_creatureUpdate.original(creature);
        return;
    }
    const int owner = creatureOwner(creature);
    const int slot = owner >= 0 ? owner : creatureTarget(creature);
    creaturewatch::updatedAs(creature, slot);
    int32_t& area = mem<int32_t>(addr::kCameraArea);
    const int32_t frameArea = area;
    if (g.areaKnown[slot]) area = g.area[slot];
    if (slot == 0) {
        g_creatureUpdate.original(creature);
        area = frameArea;
        shareBossBar(0);
        return;
    }
    const int16_t exitState = mem<int16_t>(addr::kExitState);
    const int16_t fadeTimer = mem<int16_t>(addr::kFadeTimer);
    const int16_t own = ownExitState(slot, exitState);
    switchTo(slot);
    mem<int16_t>(addr::kExitState) = own;
    // The sounds the creature starts are measured from that player's camera.
    game_fn<SetViewCameraFn>(addr::fn::SetViewCamera)(&mem<Camera>(addr::kCamera));
    g_creatureUpdate.original(creature);
    area = frameArea;
    switchTo(0);
    game_fn<SetViewCameraFn>(addr::fn::SetViewCamera)(&mem<Camera>(addr::kCamera));
    checkDeath(slot, own, exitState, fadeTimer);
    shareBossBar(slot);
}

// A level object tilts by where the player standing on it is: the tilt runs
// in the context of the first player whose own collision pass found him
// standing on it.
int __cdecl tiltObject(int object, int node, int angle, int a4, int min, int max, int speed) {
    int slot = g.current;
    if (anyOthers() && object >= 0 && object < addr::kCollisionObjectCount) {
        for (int s = 0; s < kMaxPlayers; ++s) {
            if (!g.contactsKnown[s] || (s != 0 && !g.valid[s])) continue;
            const uint8_t flags = g.contacts[s][object].flags & (addr::kObjectTouched | addr::kObjectStoodOn);
            if (flags == addr::kObjectStoodOn) {
                slot = s;
                break;
            }
        }
    }
    if (slot == g.current) return g_tiltObject.original(object, node, angle, a4, min, max, speed);
    const int from = g.current;
    switchTo(slot);
    const int result = g_tiltObject.original(object, node, angle, a4, min, max, speed);
    switchTo(from);
    return result;
}

// Only player 1's PushUpdate moves the shared pushable blocks by the frame's
// ticks: for the other players the loop reads a count of 0.
void __cdecl pushMotion(hook::Registers* registers) {
    if (g.current != 0) registers->eax = 0;
}

// CreatureHit has taken a hit's damage: a player's hit runs as that player
// (his own collision pass, his laser, or the update of his particle).
void __cdecl creatureDamaged(hook::Registers* registers) {
    // The stub pushed a return address and the flags above the game's esp.
    const uintptr_t from = *reinterpret_cast<const uint32_t*>(registers->esp + 8 + addr::kHitReturnOffset);
    for (const uintptr_t hit : addr::kPlayerHitReturns)
        if (from == hit) g.lastHitter = g.current;
}

// A normal level's boss token is shown to every player in the boss's fight,
// each with his own camera turned to it (CameraTo for kPlayer, 0x4A0E16); to
// the player whose hit last hurt a creature when none is. The level scripts
// count to it by kFrameTicks, which is 0 in the other players' runs, so the
// count ends in player 1's run and the token was shown in the next run that
// reaches it, the second player's (level 11, 0x42AC65..0x42AC9B). ShowToken
// shows a token once (kTokenShown); for each further player the flag is
// cleared again, and the call writes the same values as the first.
void __cdecl showToken(int token, int noCamera) {
    int32_t& shown = mem<int32_t>(addr::kTokenShown + addr::kTokenShownSize * static_cast<uint32_t>(token));
    if (token != addr::fn::kBossToken || noCamera != 0 || shown != 0 || !anyOthers())
        return g_showToken.original(token, noCamera);
    std::array<bool, kMaxPlayers> fighting{};
    bool any = false;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        fighting[slot] = alive(slot) && g.bossBarAge[slot] <= kBossFightTicks;
        any = any || fighting[slot];
    }
    if (!any) fighting[alive(g.lastHitter) ? g.lastHitter : g.current] = true;
    const int from = g.current;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!fighting[slot]) continue;
        shown = 0;
        if (slot != from) switchTo(slot);
        g_showToken.original(token, noCamera);
        if (slot != from) switchTo(from);
    }
}

// Makes WorldUpdate measure each creature from the camera activationCamera
// picks: its x through the inline hook, its y and z through the operands of
// the two loads that follow.
bool installActivation() {
    const hook::Patch32 patches[] = {
        {addr::kActivationCameraY, static_cast<uint32_t>(addr::kCamera + 4),
         reinterpret_cast<uint32_t>(&g_activationY)},
        {addr::kActivationCameraZ, static_cast<uint32_t>(addr::kCamera + 8),
         reinterpret_cast<uint32_t>(&g_activationZ)},
    };
    return hook::matches(patches, "creature activation") &&
           hook::installInline(addr::kActivationCameraX, &activationCamera, "ActivationCamera") &&
           hook::apply(patches);
}

}  // namespace

int nearestPlayer(const uint8_t* creature) { return std::max(0, nearestOf(creature, nullptr)); }

// Begins a round of player passes: the other players', run after the level's
// code has set the moving objects' velocities and the turning objects' spins,
// and player 1's in the next frame. Each pass moves a moving object by its
// velocity and turns a turning one by its spin, so within a round only the
// first pass that does may keep the move.
void beginMovingRound() {
    for (int i = 0; i < addr::kCollisionObjectCount; ++i) {
        MovingObject& m = g.moving[i];
        const uint8_t* object = collisionObject(i);
        const int index = *reinterpret_cast<const int16_t*>(object + addr::kObjectInstance);
        m.instance = nullptr;
        m.rotation = nullptr;
        m.moved = false;
        if ((object[addr::kObjectFlags] & addr::kObjectMoving) && index >= 0 && index < addr::kCollisionInstanceCount) {
            m.instance = reinterpret_cast<int32_t*>(addr::kCollisionInstances + index * addr::kCollisionEntrySize);
            readInstance(m.instance, m.start);
        }
        if (object[addr::kObjectFlags] & addr::kObjectTurning) {
            m.rotation = reinterpret_cast<int16_t*>(collisionObject(i) + addr::kObjectRotation);
            readRotation(m.rotation, m.turnStart);
        }
    }
}

void bossBarFrame() {
    const int32_t ticks = mem<int32_t>(addr::kFrameTicks);
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        int32_t& age = g.bossBarAge[slot];
        if (!has(slot)) age = kBossFightTicks + 1;
        else if (varOf<int16_t>(slot, addr::kBossBarTimer) > 0) age = 0;
        else if (age <= kBossFightTicks) age += ticks;
    }
}

void forgetBossBars() { g.bossBarAge.fill(kBossFightTicks + 1); }

int playerObjectFlags(int slot, int object, int flags) {
    if (!anyOthers() || object < 0 || object >= addr::kCollisionObjectCount || !g.contactsKnown[slot]) return flags;
    return (flags & ~kContactFlags) | g.contacts[slot][object].flags;
}

int ownObjectFlags(int object, int flags) { return playerObjectFlags(g.current, object, flags); }

bool installWorld() {
    return installActivation() && hook::installInline(addr::kPushMotion, &pushMotion, "PushMotion") &&
           g_creatureVisibility.install(addr::fn::CreatureVisibility, &creatureVisibility, "CreatureVisibility") &&
           hook::installInline(addr::kAimFlagsTest, &aimFlags, "AimFlags") &&
           hook::installInline(addr::kCreatureDamage, &creatureDamaged, "CreatureDamage") &&
           g_showToken.install(addr::fn::ShowToken, &showToken, "ShowToken") &&
           g_playerUpdate.install(addr::fn::PlayerUpdate, &playerUpdate, "PlayerUpdate") &&
           g_creatureUpdate.install(addr::fn::CreatureUpdate, &creatureUpdate, "CreatureUpdate") &&
           g_tiltObject.install(addr::fn::TiltObject, &tiltObject, "TiltObject");
}

}  // namespace ts2::players
