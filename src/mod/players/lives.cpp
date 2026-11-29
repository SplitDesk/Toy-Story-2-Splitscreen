// Deaths, restarts and lives per player: out of lives a player watches
// another and comes back at the start point; the most lives are saved.

#include "mod/players/shared.hpp"

#include <algorithm>
#include <cstring>
#include <utility>

#include "common/log.hpp"

namespace ts2::players {
namespace {

using PlayerHurtFn = void(__cdecl*)(int angle, int flags);
using SaveProgressFn = void(__cdecl*)(void* progress);

hook::Hook<VoidFn> g_playerRestart, g_clearParticles;
hook::Hook<PlayerHurtFn> g_playerHurt;
// [Debug] WatchHurt: logs each PlayerHurt call.
bool g_watchHurt = false;
hook::Hook<SaveProgressFn> g_saveProgress;

// The player functions LevelFrame runs for player 1 that a player who is
// watching does not run (and PlayerStep4100F0, in particles.cpp).
constexpr const hook::Code* kWatcherSkips[] = {
    &addr::fn::PlayerStep4A28F0, &addr::fn::PlayerStep4A0F80, &addr::fn::PlayerStep4A62A0,
    &addr::fn::PlayerPostUpdate, &addr::fn::PlayerStep4A2D80,
};

constexpr size_t kWatcherSkipCount = sizeof kWatcherSkips / sizeof kWatcherSkips[0];
std::array<hook::Hook<VoidFn>, kWatcherSkipCount> g_watcherSkips;

// Whether PlayerRestart is restarting one player outside the level loop,
// which keeps the particle pool.
bool g_keepWorld = false;

void startWatching(int slot, int target) {
    g.watching[slot] = true;
    g.dying[slot] = 0;
    std::memcpy(g.watchedRestart[slot].data(), &varOf<uint8_t>(target, addr::kRestartPoint), addr::kRestartPointSize);
    TS2_LOG_INFO("player %d: out of lives, watching player %d", slot + 1, target + 1);
}

// Restarts the current player with the game's own restart (PlayerRestart) and
// what the level loop's start then does for him (0x49DBD6..0x49DC43), without
// touching the other players or the world: the particle pool and the shared
// variables PlayerRestart clears are kept.
void restartCurrent() {
    constexpr size_t kSharedSize = [] {
        size_t size = 0;
        for (const addr::Block& b : addr::kRestartShared) size += b.size;
        return size;
    }();
    std::array<uint8_t, kSharedSize> shared;
    size_t at = 0;
    for (const addr::Block& b : addr::kRestartShared) {
        std::memcpy(shared.data() + at, reinterpret_cast<const void*>(b.at), b.size);
        at += b.size;
    }
    g_keepWorld = true;
    g_playerRestart.original();
    g_keepWorld = false;
    at = 0;
    for (const addr::Block& b : addr::kRestartShared) {
        std::memcpy(reinterpret_cast<void*>(b.at), shared.data() + at, b.size);
        at += b.size;
    }
    mem<uint16_t>(addr::kPadNow) = mem<uint16_t>(addr::kPadPrev) = 0;
    mem<uint16_t>(addr::kPadActions) = mem<uint16_t>(addr::kPadActionsPrev) = 0;
    mem<uint16_t>(addr::kPadActionsOld) = mem<uint16_t>(addr::kPadActionsOlder) = 0;
    if (g.current == 0) {
        mem<int16_t>(addr::kFadeTimer) = addr::kFadeStartTicks;
        g.sharedHold = false;
    } else {
        g.respawnHold[g.current] = addr::kFadeStartTicks;
    }
    fadeOwn(addr::kFadeNormal, addr::kFadeNormal, addr::kFadeNormal, addr::kFadeLevelSpeed);
}

// Player 1's restart by the level loop empties the particle pool: the other
// players' particles are gone, and they are not held by the fade-in.
void __cdecl playerRestart() {
    g_playerRestart.original();
    if (!anyOthers()) return;
    for (int slot = 1; slot < kMaxPlayers; ++slot) {
        if (!g.valid[slot]) continue;
        for (const addr::Handle& h : addr::kPlayerHandles) std::memcpy(inContext(slot, h.at), &h.none, sizeof h.none);
    }
    g.particleOwner.fill(0);
    g.sharedHold = false;
    TS2_LOG_INFO("player 1: restarted, %d lives left", mem<int16_t>(addr::kPlayerLives));
}

// Player 1's death with no lives left, while another player plays on: he
// watches that player instead of the game ending. The level loop then
// restarts him with the life given here, which PlayerRestart takes.
void __cdecl deathBranch(hook::Registers*) {
    if (mem<int16_t>(addr::kExitState) != addr::kExitDied || mem<int32_t>(addr::kExitGame) != 0 || !anyOthers())
        return;
    if (mem<int16_t>(addr::kPlayerLives) != 0) return;
    const int target = watchTarget(0);
    if (target < 0) return;
    mem<int16_t>(addr::kPlayerLives) = 1;
    startWatching(0, target);
}

// PlayerRestart keeps the particle pool when it restarts one player outside
// the level loop.
void __cdecl clearParticles() {
    if (!g_keepWorld) g_clearParticles.original();
}

// The game keeps one Buzz's lives and health between levels and in the save
// (SaveProgress, 0x4A2C84..0x4A2CAF): they are those of the player with the
// most lives, the one with more health of those with as many. Every player
// then starts the next level with them, as a new player's context is a copy
// of player 1.
void __cdecl saveProgress(void* progress) {
    int16_t& lives = mem<int16_t>(addr::kPlayerLives);
    int16_t& health = mem<int16_t>(addr::kPlayerHealth);
    const int16_t ownLives = lives, ownHealth = health;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!has(slot)) continue;
        const int16_t slotLives = varOf<int16_t>(slot, addr::kPlayerLives);
        const int16_t slotHealth = varOf<int16_t>(slot, addr::kPlayerHealth);
        if (slotLives > lives || (slotLives == lives && slotHealth > health)) {
            lives = slotLives;
            health = slotHealth;
        }
    }
    if (lives != ownLives || health != ownHealth)
        TS2_LOG_INFO("progress saved with %d lives and %d health (player 1 has %d and %d)", lives, health, ownLives,
                     ownHealth);
    g_saveProgress.original(progress);
    lives = ownLives;
    health = ownHealth;
}

// A player who is watching cannot be hurt.
void __cdecl playerHurt(int angle, int flags) {
    if (g_watchHurt)
        TS2_LOG_INFO("PlayerHurt(0x%X, %d) from 0x%08X as player %d (health %d)%s", angle, flags,
                     static_cast<unsigned>(TS2_RETURN_ADDRESS()), g.current + 1, mem<int16_t>(addr::kPlayerHealth),
                     g.watching[g.current] ? ", watching: ignored" : "");
    if (!g.watching[g.current]) g_playerHurt.original(angle, flags);
}

// The player functions of a player who is watching do not run.
template <size_t N>
void __cdecl watcherSkip() {
    if (!g.watching[g.current]) g_watcherSkips[N].original();
}

template <size_t... N>
bool installWatcherSkips(std::index_sequence<N...>) {
    return (g_watcherSkips[N].install(*kWatcherSkips[N], &watcherSkip<N>, "PlayerStep") && ...);
}

}  // namespace

// Returns whether player `slot` plays on: he has a Buzz, is not watching, and
// is not dying without a life left.
bool alive(int slot) {
    if (!has(slot) || g.watching[slot]) return false;
    return g.dying[slot] == 0 || varOf<int16_t>(slot, addr::kPlayerLives) != 0;
}

// Returns the player a player out of lives watches: the first other one who
// plays on, or -1.
int watchTarget(int slot) {
    for (int other = 0; other < kMaxPlayers; ++other)
        if (other != slot && alive(other)) return other;
    return -1;
}

// One frame of the current player's death, as FrameTimers runs player 1's
// (0x4A2BAD..0x4A2C06): the fade to black, and at its end his restart, or
// with no lives left watching another player.
void stepDeath() {
    const int slot = g.current;
    const int32_t ticks = mem<int32_t>(addr::kFrameTicks);
    int32_t& left = g.dying[slot];
    left = std::max(0, left - ticks);
    if (left < addr::kFadeBlackTicks && left + ticks >= addr::kFadeBlackTicks)
        fadeOwn(0, 0, 0, addr::kFadeLevelSpeed);
    if (left > 0) return;
    if (mem<int16_t>(addr::kPlayerLives) != 0) {
        restartCurrent();
        TS2_LOG_INFO("player %d: restarted, %d lives left", slot + 1, mem<int16_t>(addr::kPlayerLives));
        return;
    }
    if (const int target = watchTarget(slot); target >= 0) startWatching(slot, target);
}

// The exit state the code of player `slot`, past the first, runs with: his
// own death while he is dying, and not player 1's. Buzz's animation follows
// it (kExitDied picks the death animation, PlayerPostUpdate 0x4016CD), and
// the hazards hurt him only while it is 0 (0x4345E3, 0x436C45).
int16_t ownExitState(int slot, int16_t shared) {
    if (g.dying[slot] != 0) return addr::kExitDied;
    return shared == addr::kExitDied ? 0 : shared;
}

// A player past the first dies on his own: the level carries on, his screen
// fades to black as the game's does, and then he restarts at his restart
// point or, with no lives left, watches another player. When nobody else
// plays on, the game's own death goes on, which ends the game. An end of the
// level his code makes stays, for everyone: his event's end when the level's
// token ends it (kExitState 1 and kFadeTimer at 0x4A1885..0x4A1898). `own` is
// the exit state his code ran with, `exitState` and `fadeTimer` the shared
// ones before it.
void checkDeath(int slot, int16_t own, int16_t exitState, int16_t fadeTimer) {
    const int16_t after = mem<int16_t>(addr::kExitState);
    if (after != own && after != 0 && after != addr::kExitDied) {
        TS2_LOG_INFO("player %d ended the level (exit state %d)", slot + 1, after);
        return;
    }
    const bool died = own == 0 && after == addr::kExitDied;
    if (died && varOf<int16_t>(slot, addr::kPlayerLives) == 0 && watchTarget(slot) < 0) {
        TS2_LOG_INFO("player %d died with no lives left and nobody else playing: game over", slot + 1);
        return;
    }
    const int16_t timer = mem<int16_t>(addr::kFadeTimer);
    mem<int16_t>(addr::kExitState) = exitState;
    if (!died) return;
    mem<int16_t>(addr::kFadeTimer) = fadeTimer;
    g.dying[slot] = timer;
    TS2_LOG_INFO("player %d died", slot + 1);
}

// Puts a player who joins at the level's start point with the game's own
// restart, keeping his lives (the restart takes one).
void placeAtStart(int slot) {
    const int from = g.current;
    switchTo(slot);
    std::memcpy(reinterpret_cast<void*>(addr::kRestartPoint), g.startPoint.data(), addr::kRestartPointSize);
    const int16_t lives = mem<int16_t>(addr::kPlayerLives);
    restartCurrent();
    mem<int16_t>(addr::kPlayerLives) = lives;
    switchTo(from);
    TS2_LOG_INFO("player %d: placed at the start point", slot + 1);
}

// A player out of lives comes back, with one life, at the level's start point
// once the player he watches reaches a new restart point.
void reviveWatchers() {
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!g.watching[slot]) continue;
        const int target = watchTarget(slot);
        if (target < 0) continue;
        const uint8_t* restart = &varOf<uint8_t>(target, addr::kRestartPoint);
        if (std::memcmp(restart, g.watchedRestart[slot].data(), addr::kRestartPointSize) == 0) continue;
        std::memcpy(&varOf<uint8_t>(slot, addr::kRestartPoint), g.startKnown ? g.startPoint.data() : restart,
                    addr::kRestartPointSize);
        varOf<int16_t>(slot, addr::kPlayerLives) = 1;
        g.watching[slot] = false;
        const int from = g.current;
        switchTo(slot);
        restartCurrent();
        switchTo(from);
        TS2_LOG_INFO("player %d: back at the start point after player %d reached a restart point", slot + 1,
                     target + 1);
    }
}

bool installLives(bool watchHurt) {
    g_watchHurt = watchHurt;
    return g_clearParticles.install(addr::fn::ClearParticles, &clearParticles, "ClearParticles") &&
           g_playerHurt.install(addr::fn::PlayerHurt, &playerHurt, "PlayerHurt") &&
           g_saveProgress.install(addr::fn::SaveProgress, &saveProgress, "SaveProgress") &&
           installWatcherSkips(std::make_index_sequence<kWatcherSkipCount>{}) &&
           hook::installInline(addr::kDeathBranch, &deathBranch, "DeathBranch") &&
           g_playerRestart.install(addr::fn::PlayerRestart, &playerRestart, "PlayerRestart");
}

}  // namespace ts2::players
