// The HUD, the talk text and the token menu, each player's in his own view.

#include "mod/players/shared.hpp"

#include "core/pad_mapping.hpp"
#include "mod/splitscreen.hpp"

namespace ts2::players {
namespace {

using TextLineFn = void(__cdecl*)(int y, const char* text, int a, int b, int c, int wide);

hook::Hook<VoidFn> g_hudBuild, g_pathControl;

// Whether HudBuild is drawing the token menu of a player past the first, and
// what the call that draws its "exit level?" line called before the mod took
// it.
bool g_keepPlayingOnly = false;
TextLineFn g_exitChoiceLine = nullptr;

// The token menu's "exit level?" line: the game's text routine, or whatever
// that call reached before (another mod's), except for a player past the
// first.
void __cdecl exitChoiceLine(int y, const char* text, int a, int b, int c, int wide) {
    if (!g_keepPlayingOnly) g_exitChoiceLine(y, text, a, b, c, wide);
}

bool installExitChoiceLine() {
    uintptr_t previous = 0;
    if (!hook::codeMatches(addr::kExitChoiceLineCall, "token menu exit line call") ||
        !hook::redirectCall(addr::kExitChoiceLineCallAt, reinterpret_cast<void*>(&exitChoiceLine), &previous,
                            "token menu exit line"))
        return false;
    g_exitChoiceLine = reinterpret_cast<TextLineFn>(previous);
    return true;
}

// The talk text box a player's cutscene path queues is drawn only in his
// view.
void __cdecl pathControl() {
    if (g.watching[g.current]) return;
    if (!anyOthers()) return g_pathControl.original();
    split::setSpriteOwner(g.current);
    g_pathControl.original();
    split::setSpriteOwner(-1);
}

// The step PauseFrame gives the selected line's pulse (0x49E330..0x49E350),
// once a frame while a pause menu is open.
void stepMenuPulse() {
    int16_t& pulse = mem<int16_t>(addr::kMenuPulse);
    if (pulse < addr::kMenuPulseStop) pulse = (pulse + mem<int32_t>(addr::kFrameTicks)) & addr::kMenuPulseMask;
}

// Each player's HUD and event text are built in his context, and drawn only
// in his view. A player's pause menu is drawn by HudBuild while kPaused is
// set, with the menu's shared variables set to his.
void __cdecl hudBuild() {
    if (TS2_RETURN_ADDRESS() != addr::kHudFromLevelFrame || !anyOthers()) return g_hudBuild.original();
    const int from = g.current;
    const PauseShared saved = PauseShared::read();
    bool anyMenu = saved.paused != 0;
    for (int slot = 0; slot < kMaxPlayers; ++slot) anyMenu = anyMenu || (has(slot) && g.menuOpen[slot]);
    if (anyMenu) stepMenuPulse();
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!has(slot)) continue;
        switchTo(slot);
        split::setSpriteOwner(slot);
        const bool menu = slot == 0 ? saved.paused != 0 || g.menuOpen[0] : g.menuOpen[slot];
        mem<int16_t>(addr::kPaused) = menu ? 1 : 0;
        if (menu && slot != 0) {
            PauseShared::writeMenu(g.menus[slot]);
            mem<int32_t>(addr::kPauseCameraTimer) = addr::kPauseMenuTicks;
        }
        // The token menu of a player past the first offers only "keep on
        // playing": its choice stays 0, Down does not reach it, and its
        // "exit level?" line is not drawn.
        const uint16_t buttons = mem<uint16_t>(addr::kPadNow);
        g_keepPlayingOnly = slot != 0 && mem<int32_t>(addr::kEventState) == addr::kEventMenuState;
        if (g_keepPlayingOnly) {
            mem<int32_t>(addr::kEventChoice) = 0;
            mem<uint16_t>(addr::kPadNow) = buttons & ~gameinput::kDown;
        }
        // An active event shows on its owner's HUD only.
        const auto events = ownedEvents();
        std::array<int32_t, levels::kMaxOwnedEvents> eventStates{};
        for (size_t n = 0; n < events.size(); ++n) {
            eventStates[n] = mem<int32_t>(events[n].active);
            const int owner = eventOwner(n);
            if (owner >= 0 && owner != slot) mem<int32_t>(events[n].active) = 0;
        }
        g_hudBuild.original();
        for (size_t n = 0; n < events.size(); ++n) mem<int32_t>(events[n].active) = eventStates[n];
        if (g_keepPlayingOnly) mem<uint16_t>(addr::kPadNow) = buttons;
        g_keepPlayingOnly = false;
        mem<int16_t>(addr::kPaused) = saved.paused;
        mem<int32_t>(addr::kPauseCameraTimer) = saved.cameraTimer;
        PauseShared::writeMenu(saved.menu);
    }
    split::setSpriteOwner(-1);
    switchTo(from);
}

}  // namespace

bool installHud() {
    return g_hudBuild.install(addr::fn::HudBuild, &hudBuild, "HudBuild") &&
           g_pathControl.install(addr::fn::PathControl, &pathControl, "PathControl") && installExitChoiceLine();
}

}  // namespace ts2::players
