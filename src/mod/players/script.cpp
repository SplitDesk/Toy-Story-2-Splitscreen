// The level script's runs, its area sections, the events a player owns
// (races) and the talks.

#include "mod/players/shared.hpp"

#include <cstdint>

#include "common/log.hpp"

namespace ts2::players {
namespace {

using StartTalkFn = void(__cdecl*)(int creature, int path, int, int, int, int);
using SetObjectVelocityFn = void(__cdecl*)(int object, int x, int y, int z);
using MoveObjectPathFn = void(__cdecl*)(int object, int node, int script, int timer, int speed);
using SetObjectSpinFn = void(__cdecl*)(int object, int x, int y, int z);

hook::Hook<StartTalkFn> g_startTalk;
hook::Hook<SetObjectVelocityFn> g_setObjectVelocity;
hook::Hook<MoveObjectPathFn> g_moveObjectPath;
hook::Hook<SetObjectSpinFn> g_setObjectSpin;
hook::Hook<VoidFn> g_playerCollideCreatures;

// What LevelFrame's call of LevelScript called before the mod took it.
LevelScriptFn g_levelScript = nullptr;

// An extra run of the level script: its area sections, when live, advance by
// the frame's ticks; the rest of it does not.
bool g_extraScriptRun = false;
LiveSections g_live;
int32_t g_scriptTicks = 0;
int g_loggedNoSectionsLevel = 0;

// [Debug] WatchVars: the variables watched, and their values when last seen.
std::vector<uintptr_t> g_watchVars;
std::vector<int32_t> g_watchValues;

// Logs each watched variable that changed since it was last seen, with where
// the change was seen: `when` is "before" or "after" a run of the script.
void logWatchVars(const char* when) {
    for (size_t n = 0; n < g_watchVars.size(); ++n) {
        const int32_t value = mem<int32_t>(g_watchVars[n]);
        if (value == g_watchValues[n]) continue;
        TS2_LOG_INFO("0x%08X: %d -> %d, seen %s the %s run as player %d", static_cast<unsigned>(g_watchVars[n]),
                     g_watchValues[n], value, when, g_extraScriptRun ? "extra" : "main", g.current + 1);
        g_watchValues[n] = value;
    }
}

// An active event is cancelled only by its owner: for the other players its
// cancel test reads the event's area.
void __cdecl eventCancelTest(hook::Registers* registers) {
    const auto events = ownedEvents();
    for (size_t n = 0; n < events.size(); ++n) {
        const int owner = eventOwner(n);
        if (owner >= 0 && owner != g.current) registers->eax = static_cast<uint32_t>(events[n].area);
    }
}

// What a run of the script does not see of the level's owned events:
// - an active event whose code runs in every run is active only in its
//   owner's own run: in the others (the other players' and the extra run as
//   player 1) its state reads 0 and its creature's kCreatureTalk is clear,
//   so the run neither advances, cancels nor starts it (level 2:
//   0x419225..0x419516), and it advances once a frame (level 4's timer is
//   taken one from in each run that sees it, 0x41D60B);
// - a talk to an event's creature is seen only by the talker's own run. The
//   talk's cutscene timer 0x50A1F8 is in each player's context: StartTalk
//   sets it (0x402935, 0x40293C) and PathControl clears it at the talk's end
//   (0x402B03), and right after StartTalk the script starts the event once
//   it reads 0 (level 1: 0x41809E, level 2: 0x4192AC). Started in another
//   player's run, the event would start at once, during the talk.
struct HiddenEvents {
    std::array<bool, levels::kMaxOwnedEvents> state{};
    std::array<bool, levels::kMaxOwnedEvents> talk{};
    std::array<int32_t, levels::kMaxOwnedEvents> stateValue{};
};

// The current run's hidden events; null outside a run of the script.
const HiddenEvents* g_hidden = nullptr;

uint16_t& creatureFlags(int creature) {
    return mem<uint16_t>(addr::kCreatureRecords + static_cast<uint32_t>(creature) * addr::kCreatureRecordSize +
                         addr::kCreatureFlags);
}

// Returns the player who talked to `creature` and has not had his talk
// started yet, or -1.
int pendingTalker(int creature) {
    const int talker = g.talker[creature] - 1;
    return talker >= 0 && has(talker) ? talker : -1;
}

HiddenEvents hideOthersEvents() {
    HiddenEvents hidden;
    const auto events = ownedEvents();
    for (size_t n = 0; n < events.size(); ++n) {
        const addr::OwnedEvent& e = events[n];
        const int owner = eventOwner(n);
        const int talker = pendingTalker(e.creature);
        uint16_t& flags = creatureFlags(e.creature);
        hidden.state[n] = e.area == addr::kNoArea && owner >= 0 && !(owner == g.current && ownScriptRun());
        hidden.talk[n] = (flags & addr::kCreatureTalk) && (hidden.state[n] || (talker >= 0 && talker != g.current));
        if (hidden.state[n]) {
            hidden.stateValue[n] = mem<int32_t>(e.active);
            mem<int32_t>(e.active) = 0;
        }
        if (hidden.talk[n]) flags &= static_cast<uint16_t>(~addr::kCreatureTalk);
    }
    return hidden;
}

void showEvents(const HiddenEvents& hidden) {
    const auto events = ownedEvents();
    for (size_t n = 0; n < events.size(); ++n) {
        const addr::OwnedEvent& e = events[n];
        if (hidden.state[n] && mem<int32_t>(e.active) == 0) mem<int32_t>(e.active) = hidden.stateValue[n];
        if (hidden.talk[n]) creatureFlags(e.creature) |= addr::kCreatureTalk;
    }
}

// LevelFrame's run of the level script, as player 1, with his camera area for
// the script.
void __cdecl levelFrameScript(int level) {
    int32_t& area = mem<int32_t>(addr::kCameraArea);
    const int32_t frameArea = area;
    area = scriptArea(g.current, area);
    const auto states = hideOthersEvents();
    g_hidden = &states;
    logWatchVars("before");
    g_levelScript(level);
    logWatchVars("after");
    g_hidden = nullptr;
    showEvents(states);
    area = frameArea;
}

// A live run's section gets the frame's ticks. The start instruction has run
// before the handler, so one that loaded kFrameTicks into ecx loaded 0.
template <bool PlayerArea, bool LoadsEcx>
void __cdecl sectionStart(hook::Registers* registers) {
    if (!g_extraScriptRun || !(PlayerArea ? g_live.player : g_live.camera)) return;
    mem<int32_t>(addr::kFrameTicks) = g_scriptTicks;
    if constexpr (LoadsEcx) registers->ecx = static_cast<uint32_t>(g_scriptTicks);
}

hook::InlineHandler sectionStartFor(const addr::AreaSection& section) {
    const bool player = section.variable == addr::kPlayerArea;
    if (section.startLoadsTicks) return player ? &sectionStart<true, true> : &sectionStart<false, true>;
    return player ? &sectionStart<true, false> : &sectionStart<false, false>;
}

void __cdecl areaSectionEnd(hook::Registers*) {
    if (g_extraScriptRun) mem<int32_t>(addr::kFrameTicks) = 0;
}

void __cdecl areaSectionEndTicks(hook::Registers* registers) {
    if (!g_extraScriptRun) return;
    mem<int32_t>(addr::kFrameTicks) = 0;
    registers->ecx = 0;
}

// Records the player who talks to a creature.
void recordTalker(uint32_t creature) {
    const uint32_t offset = creature - static_cast<uint32_t>(addr::kCreatureRecords);
    if (creature < addr::kCreatureRecords || offset >= addr::kCreatureRecordCount * addr::kCreatureRecordSize ||
        offset % addr::kCreatureRecordSize != 0)
        return;
    g.talker[offset / addr::kCreatureRecordSize] = static_cast<uint8_t>(g.current + 1);
}

void __cdecl talkFromCollide(hook::Registers* registers) { recordTalker(registers->edi); }

void __cdecl talkFromPlayer(hook::Registers* registers) { recordTalker(registers->esi); }

// A talk belongs to the player who talked to the creature. The level script
// that starts it runs as another player, so the talk's cutscene, which holds
// and moves Buzz, is started in the talker's context.
void __cdecl startTalk(int creature, int path, int a3, int a4, int a5, int a6) {
    int slot = g.current;
    if (creature >= 0 && creature < addr::kCreatureRecordCount && g.talker[creature] != 0) {
        slot = g.talker[creature] - 1;
        g.talker[creature] = 0;
        if (!has(slot)) slot = g.current;
    }
    const auto events = ownedEvents();
    for (size_t n = 0; n < events.size(); ++n)
        if (events[n].creature == creature) g.eventOwner[n] = static_cast<uint8_t>(slot + 1);
    if (slot == g.current) return g_startTalk.original(creature, path, a3, a4, a5, a6);
    const int from = g.current;
    switchTo(slot);
    g_startTalk.original(creature, path, a3, a4, a5, a6);
    switchTo(from);
}

// Whether PlayerCollideCreatures' distance test is right for `creature` and
// the player in kPlayer: its sum of squares wraps below 0, and so passes,
// for a creature about 1,480,000 or more away. With one player every active
// creature is near him; with several, one active near another player can be
// that far (level 5).
bool inTouchRange(const uint8_t* creature) {
    const auto* at = reinterpret_cast<const int32_t*>(creature);
    const auto* sphere = reinterpret_cast<const int16_t*>(creature + addr::kCreatureSphere);
    const Player& player = mem<Player>(addr::kPlayer);
    const int64_t dx = (sphere[0] + at[0] - player.x) >> 5;
    const int64_t dy = (sphere[1] + at[1] - (player.y + addr::kTouchRaise)) >> 5;
    const int64_t dz = (sphere[2] + at[2] - player.z) >> 5;
    return dx * dx + dy * dy + dz * dz <= INT32_MAX;
}

// With solo missions an active event's creature collides with its owner only
// (with coop missions, with everyone: the others can block the race car), and
// a creature too far for the game's distance test (inTouchRange) with nobody:
// during the other players' collisions it is out of the list of active
// creatures. A player who is watching collides with nothing.
void __cdecl playerCollideCreatures() {
    if (g.watching[g.current]) return;
    auto* list = reinterpret_cast<uint8_t**>(addr::kCreatures);
    std::array<uint8_t*, addr::kCreatureRecordCount + 1> saved{};
    size_t count = 0;
    while (count < addr::kCreatureRecordCount && list[count]) {
        saved[count] = list[count];
        ++count;
    }
    size_t kept = 0;
    for (size_t n = 0; n < count; ++n) {
        const int owner = creatureOwner(saved[n]);
        if ((owner < 0 || owner == g.current || g.coopMissions) && inTouchRange(saved[n])) list[kept++] = saved[n];
    }
    if (kept == count) return g_playerCollideCreatures.original();
    list[kept] = nullptr;
    g_playerCollideCreatures.original();
    for (size_t n = 0; n < count; ++n) list[n] = saved[n];
    list[count] = nullptr;
}

// A run of the script that advances nothing does not set a moving collision
// object's velocity. The script sets it to where the object should be less
// where its instance is (level 2's duck, 0x419D07..0x419D40), and the players'
// collision passes move the object by it and carry the player on it. A run
// after another player's pass has moved the object would set it to 0, and the
// next pass of player 1 would neither move the object nor carry him: the run
// with the frame's ticks sets it for the whole round of passes.
void __cdecl setObjectVelocity(int object, int x, int y, int z) {
    if (g_extraScriptRun && mem<int32_t>(addr::kFrameTicks) == 0) return;
    g_setObjectVelocity.original(object, x, y, z);
}

// Nor does it step an object's path script: with no ticks its move commands
// set the object's velocity to 0 and clear kObjectMoving, so the objects
// (level 4's drawers) stopped once another player played.
void __cdecl moveObjectPath(int object, int node, int script, int timer, int speed) {
    if (g_extraScriptRun && mem<int32_t>(addr::kFrameTicks) == 0) return;
    g_moveObjectPath.original(object, node, script, timer, speed);
}

// Nor does it set an object's spin: it works the spin out from the frame's
// ticks (level 4's truck, 0x41CA26..0x41CA37), so it would set 0 and the
// passes would not turn the object (the truck stopped once another player
// played).
void __cdecl setObjectSpin(int object, int x, int y, int z) {
    if (g_extraScriptRun && mem<int32_t>(addr::kFrameTicks) == 0) return;
    g_setObjectSpin.original(object, x, y, z);
}

bool installOwnedEvents() {
    for (const levels::Level& level : levels::kLevels)
        for (const addr::OwnedEvent& e : level.ownedEvents)
            if (e.cancelTest.at != 0 && !hook::installInline(e.cancelTest, &eventCancelTest, "EventCancelTest"))
                return false;
    uintptr_t previous = 0;
    if (!hook::codeMatches(addr::kLevelScriptCall, "LevelFrame LevelScript call") ||
        !hook::redirectCall(addr::kLevelScriptCallAt, reinterpret_cast<void*>(&levelFrameScript), &previous,
                            "LevelFrame LevelScript call"))
        return false;
    g_levelScript = reinterpret_cast<LevelScriptFn>(previous);
    return true;
}

bool installAreaSections() {
    for (const levels::Level& level : levels::kLevels)
        for (const addr::AreaSection& section : level.areaSections)
            if (!hook::installInline(section.start, sectionStartFor(section), "AreaSectionStart") ||
                !hook::installInline(section.end, section.endLoadsTicks ? &areaSectionEndTicks : &areaSectionEnd,
                                     "AreaSectionEnd"))
                return false;
    return true;
}

}  // namespace

std::span<const addr::OwnedEvent> ownedEvents() {
    const levels::Level* level = levels::findLevel(mem<int32_t>(addr::kLevel));
    return level ? level->ownedEvents : std::span<const addr::OwnedEvent>{};
}

int32_t eventState(size_t n) {
    const auto events = ownedEvents();
    if (n >= events.size()) return 0;
    if (g_hidden && g_hidden->state[n]) return g_hidden->stateValue[n];
    return mem<int32_t>(events[n].active);
}

int eventOwner(size_t n) {
    const auto events = ownedEvents();
    if (n >= events.size() || g.eventOwner[n] == 0) return -1;
    const addr::OwnedEvent& e = events[n];
    const int32_t state = mem<int32_t>(e.active);
    if (state < e.activeFirst || state > e.activeLast) return -1;
    const int owner = g.eventOwner[n] - 1;
    return has(owner) ? owner : -1;
}

int creatureOwner(const uint8_t* creature) {
    const uintptr_t at = reinterpret_cast<uintptr_t>(creature);
    if (at < addr::kCreatureRecords) return -1;
    const uintptr_t offset = at - addr::kCreatureRecords;
    if (offset % addr::kCreatureRecordSize != 0) return -1;
    const int index = static_cast<int>(offset / addr::kCreatureRecordSize);
    const auto events = ownedEvents();
    for (size_t n = 0; n < events.size(); ++n)
        if (events[n].creature == index) return eventOwner(n);
    return -1;
}

int32_t scriptArea(int slot, int32_t area) {
    const auto events = ownedEvents();
    for (size_t n = 0; n < events.size(); ++n) {
        const int owner = eventOwner(n);
        if (owner >= 0 && owner != slot && area == events[n].area) return addr::kNoArea;
    }
    return area;
}

int32_t sectionArea(int slot, uintptr_t variable) {
    if (variable == addr::kPlayerArea) return varOf<int32_t>(slot, addr::kPlayerArea);
    if (g.areaKnown[slot]) return scriptArea(slot, g.area[slot]);
    return slot == 0 ? scriptArea(slot, mem<int32_t>(addr::kCameraArea)) : addr::kNoArea;
}

bool sectionAdvances(uintptr_t variable) {
    return !g_extraScriptRun || (variable == addr::kPlayerArea ? g_live.player : g_live.camera);
}

bool levelHasSections() {
    const int number = mem<int32_t>(addr::kLevel);
    const levels::Level* level = levels::findLevel(number);
    if (level && !level->areaSections.empty()) return true;
    if (g_loggedNoSectionsLevel != number) {
        g_loggedNoSectionsLevel = number;
        TS2_LOG_WARN("level %d: its script's area sections are not mapped; they follow player 1's area", number);
    }
    return false;
}

// Runs the level's script again for the current player, in his camera area.
// LevelFrame runs it once a frame for player 1, in his area: each section
// for one area advances by the frame's ticks, and the script decides by
// where the player in kPlayer is. This run advances nothing, except the
// sections of the player's areas that are `live`.
void runLevelScript(LiveSections live) {
    int32_t& ticks = mem<int32_t>(addr::kFrameTicks);
    int32_t& area = mem<int32_t>(addr::kCameraArea);
    const int32_t frameTicks = ticks, frameArea = area;
    if (g.areaKnown[g.current]) area = g.area[g.current];
    area = scriptArea(g.current, area);
    g_extraScriptRun = true;
    g_live = live;
    g_scriptTicks = frameTicks;
    ticks = 0;
    const auto states = hideOthersEvents();
    g_hidden = &states;
    logWatchVars("before");
    game_fn<LevelScriptFn>(addr::fn::LevelScript.at)(mem<int32_t>(addr::kLevel));
    logWatchVars("after");
    g_hidden = nullptr;
    showEvents(states);
    ticks = frameTicks;
    area = frameArea;
    g_extraScriptRun = false;
}

bool ownScriptRun() { return !g_extraScriptRun || g.current != 0; }

bool mainScriptRun() { return !g_extraScriptRun; }

int32_t scriptFrameTicks() { return g_extraScriptRun ? g_scriptTicks : mem<int32_t>(addr::kFrameTicks); }

bool installScript(const std::vector<uintptr_t>& watchVars) {
    g_watchVars = watchVars;
    g_watchValues.assign(watchVars.size(), 0);
    return hook::installInline(addr::kTalkFromCollide, &talkFromCollide, "TalkFromCollide") &&
           hook::installInline(addr::kTalkFromPlayer, &talkFromPlayer, "TalkFromPlayer") &&
           installAreaSections() && installOwnedEvents() &&
           g_startTalk.install(addr::fn::StartTalk, &startTalk, "StartTalk") &&
           g_setObjectVelocity.install(addr::fn::SetObjectVelocity, &setObjectVelocity, "SetObjectVelocity") &&
           g_moveObjectPath.install(addr::fn::MoveObjectPath, &moveObjectPath, "MoveObjectPath") &&
           g_setObjectSpin.install(addr::fn::SetObjectSpin, &setObjectSpin, "SetObjectSpin") &&
           g_playerCollideCreatures.install(addr::fn::PlayerCollideCreatures, &playerCollideCreatures,
                                            "PlayerCollideCreatures");
}

}  // namespace ts2::players
