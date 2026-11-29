// The screen fade, each player's own: under water, his death, his camera's
// fades. A fade the level makes for everyone, and player 1's quit from the
// pause menu, is copied to every player.

#include "mod/players/shared.hpp"

#include <cstring>

namespace ts2::players {
namespace {

using FadeToFn = void(__cdecl*)(int red, int green, int blue, int speed);

hook::Hook<FadeToFn> g_fadeTo;
hook::Hook<VoidFn> g_frameTimers;

// The screen fade is each player's (his camera goes under water, his camera
// fades). A fade the level starts while player 1 is current (level start and
// end, menus) is the other players' too.
void copyFadeToOthers() {
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !g.valid[slot]) continue;
        for (uintptr_t at : addr::kFadeTarget) *inContext(slot, at) = mem<uint8_t>(at);
        *inContext(slot, addr::kFadeSpeed) = mem<uint8_t>(addr::kFadeSpeed);
        std::memcpy(inContext(slot, addr::kWaterDepth), reinterpret_cast<const void*>(addr::kWaterDepth),
                    sizeof(int16_t));
    }
}

// Player 1's death and respawn fades are his own, unless nobody else plays on.
bool playerOneFadeIsOwn() {
    return mem<int16_t>(addr::kExitState) == addr::kExitDied && watchTarget(0) >= 0;
}

void __cdecl fadeTo(int red, int green, int blue, int speed) {
    g_fadeTo.original(red, green, blue, speed);
    if (g.current != 0 || !anyOthers()) return;
    const uintptr_t from = TS2_RETURN_ADDRESS();
    if (from == addr::kLevelLoopFadeIn || playerOneFadeIsOwn()) return;
    for (uintptr_t camera : addr::kCameraFades)
        if (from == camera) return;
    copyFadeToOthers();
}

// Player 1's "exit level" or "exit game" fades his screen to black without
// FadeTo; the level ends for everyone, so every screen fades.
void __cdecl quitFade(hook::Registers*) {
    if (g.current == 0 && anyOthers()) copyFadeToOthers();
}

void __cdecl frameTimers() {
    uint8_t before[4];
    for (int n = 0; n < 3; ++n) before[n] = mem<uint8_t>(addr::kFadeTarget[n]);
    before[3] = mem<uint8_t>(addr::kFadeSpeed);
    g_frameTimers.original();
    if (!anyOthers() || playerOneFadeIsOwn()) return;
    for (int n = 0; n < 3; ++n)
        if (before[n] != mem<uint8_t>(addr::kFadeTarget[n])) return copyFadeToOthers();
    if (before[3] != mem<uint8_t>(addr::kFadeSpeed)) copyFadeToOthers();
}

}  // namespace

void fadeOwn(int red, int green, int blue, int speed) { g_fadeTo.original(red, green, blue, speed); }

bool installFade() {
    return g_fadeTo.install(addr::fn::FadeTo, &fadeTo, "FadeTo") &&
           g_frameTimers.install(addr::fn::FrameTimers, &frameTimers, "FrameTimers") &&
           hook::installInline(addr::kQuitFade, &quitFade, "QuitFade");
}

}  // namespace ts2::players
