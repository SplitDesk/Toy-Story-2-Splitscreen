// The other players' frame, run where LevelFrame updates the particles, and
// the level's start.

#include "mod/players/shared.hpp"

#include <algorithm>
#include <cstring>
#include <iterator>

#include "common/log.hpp"
#include "core/pad_mapping.hpp"
#include "mod/collision_watch.hpp"
#include "mod/creature_watch.hpp"
#include "mod/input.hpp"

namespace ts2::players {
namespace {

using LevelStartFn = int(__cdecl*)(int level);

hook::Hook<VoidFn> g_particles;
hook::Hook<LevelStartFn> g_levelStart;

// [Debug] WatchSurface: each player's kPlayerSurface last logged.
bool g_watchSurface = false;
std::array<int32_t, kMaxPlayers> g_loggedSurface{};
std::array<bool, kMaxPlayers> g_surfaceLogged{};

// Logs each player's kPlayerSurface when it changes, with his place and the
// two values level 2's X also tests (0x419119..0x419138).
void logSurfaces() {
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!has(slot)) {
            g_surfaceLogged[slot] = false;
            continue;
        }
        const int32_t surface = varOf<int32_t>(slot, addr::kPlayerSurface);
        if (g_surfaceLogged[slot] && surface == g_loggedSurface[slot]) continue;
        g_surfaceLogged[slot] = true;
        g_loggedSurface[slot] = surface;
        const Player& p = varOf<Player>(slot, addr::kPlayer);
        TS2_LOG_INFO("player %d: surface %d at (%d, %d, %d); 0x52F38E %d, 0x53C64C %d", slot + 1, surface, p.x, p.y,
                     p.z, varOf<int16_t>(slot, addr::kPlayerWord38E), varOf<int32_t>(slot, addr::kPlayerWord64C));
    }
}

// Runs one frame of player `slot`, following LevelFrame from 0x49E0CF to
// 0x49E1A4 with the world's functions left out. The pad words are part of
// the context, so the previous frame's are still in place.
void runPlayer(int slot, LiveSections live) {
    const int16_t exitState = mem<int16_t>(addr::kExitState);
    const int16_t fadeTimer = mem<int16_t>(addr::kFadeTimer);
    const int16_t own = ownExitState(slot, exitState);
    switchTo(slot);
    buildCurrentJoints();
    mem<int16_t>(addr::kExitState) = own;
    // His camera is the sounds' listener, so the sounds his code starts are
    // measured from it.
    game_fn<SetViewCameraFn>(addr::fn::SetViewCamera)(&mem<Camera>(addr::kCamera));

    // The pause menu reads his buttons; a frame his menu has open gives his
    // Buzz none, and the buttons held when it closes reach his Buzz only after
    // they are released.
    const PadState pad = input::state(slot);
    const uint16_t buzzPrev = mem<uint16_t>(addr::kPadNow);
    mem<uint16_t>(addr::kPadPrev) = g.menuButtons[slot];
    mem<uint16_t>(addr::kPadNow) = pad.buttons;
    mem<int32_t>(addr::kStickX) = pad.stickX;
    mem<int32_t>(addr::kStickY) = pad.stickY;
    g.menuButtons[slot] = pad.buttons;
    g.releaseMask[slot] &= pad.buttons;
    const bool menuWasOpen = g.menuOpen[slot];
    if (otherPauseMenu(slot)) {
        switchTo(0);
        mem<int16_t>(addr::kExitState) = exitState;
        leaveGame(slot);
        return;
    }
    if (menuWasOpen || g.menuOpen[slot]) {
        if (!g.menuOpen[slot]) g.releaseMask[slot] = pad.buttons;
        mem<uint16_t>(addr::kPadPrev) = mem<uint16_t>(addr::kPadNow) = 0;
        mem<int32_t>(addr::kStickX) = mem<int32_t>(addr::kStickY) = 0;
    } else {
        mem<uint16_t>(addr::kPadPrev) = buzzPrev;
        mem<uint16_t>(addr::kPadNow) = pad.buttons & ~g.releaseMask[slot];
    }

    mem<uint16_t>(addr::kPadActionsOlder) = mem<uint16_t>(addr::kPadActionsOld);
    mem<uint16_t>(addr::kPadActionsOld) = mem<uint16_t>(addr::kPadActionsPrev);
    mem<uint16_t>(addr::kPadActionsPrev) = mem<uint16_t>(addr::kPadActions);
    game_fn<VoidFn>(addr::fn::MapPadActions)();
    int32_t& hold = g.respawnHold[slot];
    hold = std::max(0, hold - mem<int32_t>(addr::kFrameTicks));
    if ((mem<uint8_t>(addr::kPlayerFlags) & addr::kPlayerHeld) || hold > addr::kFadeHoldTicks ||
        (g.sharedHold && mem<int16_t>(addr::kExitState) == 0 && mem<int16_t>(addr::kFadeTimer) > addr::kFadeHoldTicks))
        mem<uint16_t>(addr::kPadActions) &= addr::kHeldActions;

    runLevelScript(live);
    game_fn<VoidFn>(addr::fn::PathControl.at)();
    game_fn<PlayerFn>(addr::fn::PlayerUpdate.at)(&mem<Player>(addr::kPlayer));
    game_fn<VoidFn>(addr::fn::CameraUpdate)();
    game_fn<SetViewCameraFn>(addr::fn::SetViewCamera)(&mem<Camera>(addr::kCamera));
    game_fn<VoidFn>(addr::fn::PlayerStep4A28F0.at)();
    // PlayerStep4A0F80 also counts down the respawn of the pickup taken last,
    // a shared timer that player 1's run has already counted down this frame
    // unless he is watching.
    int32_t& respawn = mem<int32_t>(addr::kPickupRespawnTimer);
    if (respawn > 0 && !g.watching[0]) respawn += mem<int32_t>(addr::kFrameTicks);
    game_fn<VoidFn>(addr::fn::PlayerStep4A0F80.at)();
    game_fn<VoidFn>(addr::fn::PlayerStep4A62A0.at)();
    game_fn<VoidFn>(addr::fn::PlayerStep4100F0.at)();
    if (mem<int16_t>(addr::kPlayerHealth) >= 0) game_fn<VoidFn>(addr::fn::PlayerCollideCreatures.at)();
    game_fn<VoidFn>(addr::fn::PlayerStep49EEE0)();
    mem<int16_t>(addr::kPlayerWord34A) = 0;
    game_fn<VoidFn>(addr::fn::PlayerPostUpdate.at)();
    game_fn<VoidFn>(addr::fn::PlayerStep4A2D80.at)();
    game_fn<VoidFn>(addr::fn::PlayerStep49FB40)();
    // His screen fade, which FrameTimers moves for player 1.
    game_fn<VoidFn>(addr::fn::FadeStep)();
    if (g.dying[slot] != 0) stepDeath();

    switchTo(0);
    buildCurrentJoints();
    game_fn<SetViewCameraFn>(addr::fn::SetViewCamera)(&mem<Camera>(addr::kCamera));
    checkDeath(slot, own, exitState, fadeTimer);
}

// The areas whose script sections have advanced this frame: add() keeps an
// area and returns whether it is new (kNoArea never is).
struct LiveAreas {
    std::array<int32_t, kMaxPlayers> areas{};
    int count = 0;
    bool add(int32_t area) {
        if (area == addr::kNoArea) return false;
        for (int n = 0; n < count; ++n)
            if (areas[n] == area) return false;
        if (count < kMaxPlayers) areas[count++] = area;
        return true;
    }
};

// LevelFrame's particle update follows the game's own player functions: the
// other players run before it.
void __cdecl particlesUpdate() {
    if (TS2_RETURN_ADDRESS() == addr::kParticlesFromLevelFrame) {
        creaturewatch::frame(0);
        bossBarFrame();
        visorFrame();
        const int players = input::players();
        if (players > 1) beginMovingRound();
        // The areas whose script sections have advanced this frame, for each
        // area variable.
        LiveAreas cameraAreas, playerAreas;
        cameraAreas.add(sectionArea(0, addr::kCameraArea));
        playerAreas.add(sectionArea(0, addr::kPlayerArea));
        const bool sections = levelHasSections();
        reviveWatchers();
        for (int slot = 1; slot < kMaxPlayers; ++slot) {
            if (slot >= players) {
                if (g.valid[slot]) endPlayerParticles(slot);
                g.valid[slot] = false;
                continue;
            }
            if (!g.valid[slot]) {
                createContext(slot);
                if (!g.joinOnPlayerOne && g.startKnown) placeAtStart(slot);
            }
            if (g.watching[slot]) continue;
            static constexpr const char* kPhase[] = {"player 1", "player 2", "player 3", "player 4"};
            collisionwatch::enter(slot < static_cast<int>(std::size(kPhase)) ? kPhase[slot] : "player 5+");
            LiveSections live;
            live.camera = sections && cameraAreas.add(sectionArea(slot, addr::kCameraArea));
            live.player = sections && playerAreas.add(sectionArea(slot, addr::kPlayerArea));
            runPlayer(slot, live);
        }
        // The script's decisions are left as player 1's for his next update.
        if (anyOthers()) runLevelScript({});
        if (g_watchSurface) logSurfaces();
        collisionwatch::enter("particles, drawing and player 1");
    }
    g_particles.original();
    switchTo(0);
}

int __cdecl levelStart(int level) {
    g_surfaceLogged.fill(false);
    forgetRain();
    g.particleSiteCount = 0;
    dropContexts();
    g.listCreatures = -1;
    g.nodes = {};
    g.nodesOf = 0;
    g.particleOwner.fill(0);
    const int result = g_levelStart.original(level);
    std::memcpy(g.startPoint.data(), reinterpret_cast<const void*>(addr::kRestartPoint), addr::kRestartPointSize);
    g.startKnown = true;
    return result;
}

}  // namespace

bool watchingSurface() { return g_watchSurface; }

bool installFrame(bool watchSurface) {
    g_watchSurface = watchSurface;
    return g_particles.install(addr::fn::ParticlesUpdate, &particlesUpdate, "ParticlesUpdate") &&
           g_levelStart.install(addr::fn::LevelStart, &levelStart, "LevelStart");
}

}  // namespace ts2::players
