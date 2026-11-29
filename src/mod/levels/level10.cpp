// Level 10's own hooks: its vents, air columns and lifts work for every
// player, its sounds start once a frame, and its boss fights once its talk
// is over.

#include "mod/levels/levels.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>

#include "game/levels/level10.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
namespace addr = game::addr;
namespace level10 = game::addr::level10;
using players::g;

// The boss's fight waits for the end of its talk.
constexpr boss::TalkWait kBossTalk = {level10::kBossTalkCall, level10::kBossTalkCallAt, level10::kBossStart,
                                      level10::kBossTalkTimerRead};

// The frame's ticks in a player's own run, 0 in the last run of the frame
// (player 1's again), and the frame, counted at LevelFrame's run.
int32_t g_ownTicks = 0;
uint32_t g_frame = 0;

void __cdecl scriptStart(hook::Registers*) {
    g_ownTicks = players::ownScriptRun() ? players::scriptFrameTicks() : 0;
    if (players::mainScriptRun()) ++g_frame;
}

// A vent makes its steam and puffs near the player in kPlayer, once a frame:
// only player 1's run had the frame's puff, and every run near one made its
// steam. It does it once, in LevelFrame's run, near any player.
using NearFn = int(__cdecl*)(const int32_t* a, const int32_t* b, int range);
NearFn g_near = nullptr;

int __cdecl ventNear(const int32_t* point, const int32_t* player, int range) {
    if (!players::anyOthers()) return g_near(point, player, range);
    if (!players::mainScriptRun()) return 0;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (players::alive(slot) && g_near(point, &players::varOf<int32_t>(slot, addr::kPlayer), range)) return 1;
    return 0;
}

// The air columns lift the player in kPlayer by the frame's ticks, which only
// player 1's run had: they now lift each player in his own run
// (kColumnTicksReads read g_ownTicks), and show their air and sound around
// him there.
using ColumnAirFn = void(__cdecl*)(const int32_t* point, int kind, int count);
hook::Hook<ColumnAirFn> g_columnAir;

void __cdecl columnAir(const int32_t* point, int kind, int count) {
    if (!players::anyOthers() || players::ownScriptRun()) g_columnAir.original(point, kind, count);
}

// The sounds the game starts once a frame start once a frame: every run
// started them, so they were started up to three times a frame and sounded
// as noise. A sound at a place starts once a frame at each place; a sound
// for the player starts in the first run that starts it.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

struct FrameSounds {
    uint32_t frame = 0;
    std::array<uint32_t, 16> keys{};
    size_t count = 0;
};
FrameSounds g_started;

// Returns whether `key` is new this frame, and keeps it.
bool firstThisFrame(uint32_t key) {
    if (g_started.frame != g_frame) g_started = {g_frame, {}, 0};
    for (size_t n = 0; n < g_started.count; ++n)
        if (g_started.keys[n] == key) return false;
    if (g_started.count < g_started.keys.size()) g_started.keys[g_started.count++] = key;
    return true;
}

void __cdecl placeSound(int sound, const int32_t* at) {
    const auto key = static_cast<uint32_t>(sound) * 0x9E3779B1u ^ static_cast<uint32_t>(at[0]) ^
                     static_cast<uint32_t>(at[1]) * 0x85EBCA6Bu ^ static_cast<uint32_t>(at[2]) * 0xC2B2AE35u;
    if (!players::anyOthers() || firstThisFrame(key)) g_startSound(sound, at);
}

void __cdecl frameSound(int sound, const void* at) {
    if (!players::anyOthers() || firstThisFrame(0x80000000u | static_cast<uint32_t>(sound))) g_startSound(sound, at);
}

// A lift stops while the player in kPlayer hangs from it, and LevelFrame's
// run, the one with the frame's ticks, is player 1's: it ran on under
// another player hanging from it. The run reads the hang object of a player
// who hangs from the lift when its own player does not.
bool hangsFrom(int32_t hang, int lift, uintptr_t list) {
    if (hang == lift) return true;
    for (auto* object = reinterpret_cast<const int16_t*>(list); *object != -1; ++object)
        if (hang == *object) return true;
    return false;
}

uint32_t liftHang(uint32_t hang, int lift, uintptr_t list) {
    if (!players::anyOthers() || hangsFrom(static_cast<int32_t>(hang), lift, list)) return hang;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !players::alive(slot)) continue;
        const int32_t other = players::varOf<int32_t>(slot, addr::kHangObject);
        if (hangsFrom(other, lift, list)) return static_cast<uint32_t>(other);
    }
    return hang;
}

void __cdecl lift1Hang(hook::Registers* registers) {
    registers->ecx = liftHang(registers->ecx, level10::kLift1, level10::kLift1Hangs);
}

void __cdecl lift0Hang(hook::Registers* registers) {
    registers->edx = liftHang(registers->edx, level10::kLift0, level10::kLift0Hangs);
}

bool installVents() {
    for (const hook::Code& call : level10::kVentNearCall)
        if (!hook::codeMatches(call, "level 10 vent near call")) return false;
    uintptr_t previous = 0;
    for (uintptr_t at : level10::kVentNearCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&ventNear), &previous, "level 10 vent near"))
            return false;
        g_near = reinterpret_cast<NearFn>(previous);
    }
    return true;
}

bool installColumns() {
    const auto ticks = static_cast<uint32_t>(addr::kFrameTicks);
    const auto ours = reinterpret_cast<uint32_t>(&g_ownTicks);
    hook::Patch32 patches[std::size(level10::kColumnTicksReads)];
    for (size_t n = 0; n < std::size(patches); ++n) patches[n] = {level10::kColumnTicksReads[n], ticks, ours};
    return hook::matches(patches, "level 10 column ticks") &&
           hook::installInline(level10::kScriptStart, &scriptStart, "Level10ScriptStart") &&
           g_columnAir.install(level10::kColumnAir, &columnAir, "Level10ColumnAir") && hook::apply(patches);
}

bool installSounds() {
    for (const hook::Code& call : level10::kPlaceSoundCall)
        if (!hook::codeMatches(call, "level 10 place sound call")) return false;
    for (const hook::Code& call : level10::kFrameSoundCall)
        if (!hook::codeMatches(call, "level 10 frame sound call")) return false;
    uintptr_t previous = 0;
    for (uintptr_t at : level10::kPlaceSoundCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&placeSound), &previous, "level 10 place sound"))
            return false;
        g_startSound = reinterpret_cast<StartSoundFn>(previous);
    }
    for (uintptr_t at : level10::kFrameSoundCallsAt) {
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&frameSound), &previous, "level 10 frame sound"))
            return false;
        g_startSound = reinterpret_cast<StartSoundFn>(previous);
    }
    return true;
}

}  // namespace

bool installLevel10() {
    return installVents() && installColumns() && installSounds() &&
           hook::installInline(level10::kLift1Hang, &lift1Hang, "Level10Lift1Hang") &&
           hook::installInline(level10::kLift0Hang, &lift0Hang, "Level10Lift0Hang") &&
           boss::installTalkWait(kBossTalk, "level 10 boss talk");
}

bool level10InZone(const uint8_t* creature, int slot) {
    return !boss::isUpdate(creature, level10::kBossUpdate) || boss::playerY(slot) > level10::kBossZoneBottom;
}

}  // namespace ts2::levels
