// The pause menus: shown only in the presser's view, without pausing the
// game. Player 1 has the game's menu, the others its exit game page, whose
// yes takes them out of the game.

#include "mod/players/shared.hpp"

#include <algorithm>
#include <cstring>

#include "core/pad_mapping.hpp"
#include "mod/input.hpp"

namespace ts2::players {
namespace {

using StartSoundFn = void(__cdecl*)(int sound, const void* at);
using MusicRestartFn = void(__cdecl*)(int track);

hook::Hook<VoidFn> g_pauseFrame, g_levelFrame;
hook::Hook<MusicRestartFn> g_musicRestart;

// Whether the game's pause menu is running for a player past the first.
bool g_inOtherMenu = false;

// PauseMenu restarts the music when it closes, which it stopped when it
// opened; a menu of a player past the first stopped nothing.
void __cdecl musicRestart(int track) {
    if (!g_inOtherMenu) g_musicRestart.original(track);
}

// Player 1's buttons held when his pause menu closed reach his Buzz only
// after they are released: while the menu was open his level frames had none,
// so the game would take them for new presses. The level frame's view
// wobbles are recorded from its start.
void __cdecl levelFrame() {
    beginViewsFrame();
    uint16_t& mask = g.releaseMask[0];
    if (mask != 0) {
        mask &= mem<uint16_t>(addr::kPadNow);
        mem<uint16_t>(addr::kPadNow) &= static_cast<uint16_t>(~mask);
    }
    g_levelFrame.original();
}

// Player 1's pause menu does not pause the other players. While it is open a
// frame is the game's pause menu, reading his controls, and then a level frame
// in which his Buzz gets none. The level frame's render reads the next
// controls (ReadPad: kPadPrev from kPadNow, then kPadNow), so kPadPrev is then
// set to the controls the menu read. The camera the menu puts back on closing
// is the current one.
void __cdecl pauseFrame() {
    if (!anyOthers()) {
        g.menuOpen[0] = false;
        return g_pauseFrame.original();
    }
    std::memcpy(reinterpret_cast<void*>(addr::kPauseCamera), reinterpret_cast<const void*>(addr::kCamera),
                sizeof(Camera));
    game_fn<VoidFn>(addr::fn::PauseMenu)();
    g.menuOpen[0] = mem<int16_t>(addr::kPaused) != 0;
    mem<int16_t>(addr::kPaused) = 0;

    const uint16_t buttons = mem<uint16_t>(addr::kPadNow);
    mem<uint16_t>(addr::kPadPrev) = mem<uint16_t>(addr::kPadNow) = 0;
    mem<int32_t>(addr::kStickX) = mem<int32_t>(addr::kStickY) = 0;
    game_fn<VoidFn>(addr::fn::LevelFrame.at)();
    if (!g.menuOpen[0]) g.releaseMask[0] = buttons;
    mem<uint16_t>(addr::kPadPrev) = buttons & ~g.releaseMask[0];

    if (g.menuOpen[0]) mem<int16_t>(addr::kPaused) = 1;
    g.menuOpen[0] = false;
}

}  // namespace

// The pause menu of a player past the first is the game's own on its exit
// game page ("continue", "exit game", then "are you sure?"), and does not
// pause the game. A new press of Start opens it as LevelFrame opens player
// 1's (0x49E2A1..0x49E2FD), without stopping the music. While it is open
// PauseMenu reads his buttons each frame with the menu's shared variables set
// to his; its "no" goes back to the exit game page instead of the full menu,
// and its "yes", which would end the game (it closes the menu with kExitGame
// set, 0x49F90D), takes him out of it instead. Runs in his context; returns
// whether he left.
bool otherPauseMenu(int slot) {
    const auto StartSound = reinterpret_cast<StartSoundFn>(addr::fn::StartSound);
    PauseMenuState& menu = g.menus[slot];
    if (!g.menuOpen[slot]) {
        const uint16_t pressed = mem<uint16_t>(addr::kPadNow) & ~mem<uint16_t>(addr::kPadPrev);
        if (!hasInput(pressed, gameinput::kMenu)) return false;
        g.menuOpen[slot] = true;
        menu = {addr::kPauseExitGamePage, 0, 0};
        mem<int16_t>(addr::kMenuPulse) = 0;
        StartSound(addr::kMenuOpenSound, nullptr);
        return false;
    }
    const PauseShared saved = PauseShared::read();
    mem<int16_t>(addr::kPaused) = 1;
    mem<int32_t>(addr::kPauseCameraTimer) = addr::kPauseMenuTicks;
    mem<Camera>(addr::kPauseCamera) = mem<Camera>(addr::kCamera);
    PauseShared::writeMenu(menu);
    g_inOtherMenu = true;
    game_fn<VoidFn>(addr::fn::PauseMenu)();
    g_inOtherMenu = false;
    const bool closed = mem<int16_t>(addr::kPaused) == 0;
    const bool left = closed && mem<int32_t>(addr::kExitGame) != 0;
    g.menuOpen[slot] = !closed;
    menu = {mem<int16_t>(addr::kPauseMenuPage), mem<int16_t>(addr::kPauseMenuItem), mem<int32_t>(addr::kExitGame)};
    if (menu.page != addr::kPauseExitGamePage && menu.page != addr::kPauseConfirmPage)
        menu = {addr::kPauseExitGamePage, 0, 0};
    saved.write();
    return left;
}

namespace {

// Moves player `from`'s state to slot `to`.
void movePlayer(int from, int to) {
    g.contexts[to] = g.contexts[from];
    g.valid[to] = g.valid[from];
    g.nodes[to] = g.nodes[from];
    g.shown[to] = g.shown[from];
    g.creatureInView[to] = g.creatureInView[from];
    g.creatureInViewKnown[to] = g.creatureInViewKnown[from];
    g.rooms[to] = g.rooms[from];
    g.roomsKnown[to] = g.roomsKnown[from];
    g.area[to] = g.area[from];
    g.areaKnown[to] = g.areaKnown[from];
    g.backdrop[to] = g.backdrop[from];
    g.backdropKnown[to] = g.backdropKnown[from];
    g.contacts[to] = g.contacts[from];
    g.contactsKnown[to] = g.contactsKnown[from];
    g.menuOpen[to] = g.menuOpen[from];
    g.menus[to] = g.menus[from];
    g.menuButtons[to] = g.menuButtons[from];
    g.releaseMask[to] = g.releaseMask[from];
    g.dying[to] = g.dying[from];
    g.watching[to] = g.watching[from];
    g.watchedRestart[to] = g.watchedRestart[from];
    g.respawnHold[to] = g.respawnHold[from];
    g.bossBarAge[to] = g.bossBarAge[from];
}

// Empties slot `slot`.
void clearPlayer(int slot) {
    g.valid[slot] = g.shown[slot] = g.roomsKnown[slot] = g.areaKnown[slot] = false;
    g.contactsKnown[slot] = g.creatureInViewKnown[slot] = g.backdropKnown[slot] = false;
    g.menuOpen[slot] = false;
    g.menus[slot] = {};
    g.menuButtons[slot] = 0;
    g.releaseMask[slot] = 0;
    g.dying[slot] = 0;
    g.watching[slot] = false;
    g.bossBarAge[slot] = kBossFightTicks + 1;
    g.respawnHold[slot] = 0;
}

// Returns what a reference to player `ref` becomes once player `left` has
// gone and the players after him have moved up: -1 for him.
int afterLeave(int ref, int left) { return ref == left ? -1 : ref > left ? ref - 1 : ref; }

}  // namespace

// Removes a player past the first, his Buzz and his view. The players after
// him move up one slot (JoinSlots::leave), each with his state, and what
// refers to them follows. Called as player 1.
void leaveGame(int slot) {
    endPlayerParticles(slot);
    const int players = input::players();
    input::leave(slot);
    for (int s = slot; s + 1 < players; ++s) movePlayer(s + 1, s);
    clearPlayer(players - 1);
    for (uint8_t& owner : g.particleOwner) owner = static_cast<uint8_t>(std::max(0, afterLeave(owner, slot)));
    for (uint8_t& talker : g.talker)
        if (talker != 0) talker = static_cast<uint8_t>(afterLeave(talker - 1, slot) + 1);
    for (uint8_t& owner : g.eventOwner)
        if (owner != 0) owner = static_cast<uint8_t>(afterLeave(owner - 1, slot) + 1);
    if (g.nodesOf >= slot) g.nodesOf = -1;
    g.lastHitter = afterLeave(g.lastHitter, slot);
}

bool installPause() {
    return g_pauseFrame.install(addr::fn::PauseFrame, &pauseFrame, "PauseFrame") &&
           g_levelFrame.install(addr::fn::LevelFrame, &levelFrame, "LevelFrame") &&
           g_musicRestart.install(addr::fn::MusicRestart, &musicRestart, "MusicRestart");
}

}  // namespace ts2::players
