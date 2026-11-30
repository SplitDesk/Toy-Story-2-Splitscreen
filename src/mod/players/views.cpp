// What happens around drawing each player's view (players.hpp).

#include "mod/players/shared.hpp"

#include <algorithm>
#include <cstring>
#include <utility>

#include "mod/players.hpp"

namespace ts2::players {
namespace {

// The controls of the player whose view the frame's last render shows, when
// it is not player 1's: the render reads the next controls into the game's
// variables, which are player 1's.
struct Pads {
    uint16_t now, prev;
    int32_t stickX, stickY;
    static Pads read() {
        return {mem<uint16_t>(addr::kPadNow), mem<uint16_t>(addr::kPadPrev), mem<int32_t>(addr::kStickX),
                mem<int32_t>(addr::kStickY)};
    }
    void write() const {
        mem<uint16_t>(addr::kPadNow) = now;
        mem<uint16_t>(addr::kPadPrev) = prev;
        mem<int32_t>(addr::kStickX) = stickX;
        mem<int32_t>(addr::kStickY) = stickY;
    }
};

Pads g_lastViewPads{};

// The pickups near the views drawn so far this frame.
std::vector<uint8_t> g_pickupsNear;

// The other players' aim markers hidden while a view is drawn, with their
// sprites.
std::array<std::pair<uint8_t*, uint8_t>, kMaxPlayers * std::size(addr::kAimMarkers)> g_hiddenAim{};
size_t g_hiddenAimCount = 0;

hook::Hook<VoidFn> g_startViewWobble;
// The players whose code made the views wobble (StartViewWobble) in this
// level frame.
std::array<bool, kMaxPlayers> g_wobble{};

// The picture wobbles while the player's camera is under the water: only in
// his view. kViewWobble is one variable for every view, set by his code and
// cleared at the frame's end.
void __cdecl startViewWobble() {
    g_wobble[g.current] = true;
    g_startViewWobble.original();
}

// A player's first-person aim markers are seen in his own view only: in the
// view being drawn the other players' are left without a sprite, which
// DrawParticles skips, until viewDrawn.
void hideOthersAim() {
    g_hiddenAimCount = 0;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !has(slot)) continue;
        for (uintptr_t handle : addr::kAimMarkers) {
            uint8_t* particle = handleParticle(slot, handle);
            if (!particle) continue;
            uint8_t* sprite = particle + addr::kParticleSprite;
            g_hiddenAim[g_hiddenAimCount++] = {sprite, *sprite};
            *sprite = 0;
        }
    }
}

// Returns the fixed pickups' count and the flags of the first, or 0.
int pickups(uint8_t*& flags) {
    uint8_t* list = mem<uint8_t*>(addr::kPickupList);
    if (!list) return 0;
    flags = list + sizeof(uint32_t) + addr::kPickupFlags;
    return *reinterpret_cast<const uint16_t*>(list);
}

}  // namespace

void viewDrawn() {
    restoreVisorEffects();
    for (size_t n = 0; n < g_hiddenAimCount; ++n) *g_hiddenAim[n].first = g_hiddenAim[n].second;
    g_hiddenAimCount = 0;
    std::memcpy(g.rooms[g.current].data(), reinterpret_cast<const void*>(addr::kRoomVisible), addr::kRoomCount);
    g.roomsKnown[g.current] = true;
    g.area[g.current] = mem<int32_t>(addr::kCameraArea);
    g.areaKnown[g.current] = true;
    g.backdrop[g.current] = {mem<int32_t>(addr::kBackdropYaw), mem<float>(addr::kBackdropScroll)};
    g.backdropKnown[g.current] = true;

    uint8_t* flags = nullptr;
    const int count = pickups(flags);
    g_pickupsNear.resize(count);
    for (int n = 0; n < count; ++n) g_pickupsNear[n] |= flags[n * addr::kPickupSize] & addr::kPickupNear;
}

void viewsDrawn() {
    showRain(0);
    if (g.current != 0) {
        const Pads polled = Pads::read();
        g_lastViewPads.write();
        switchTo(0);
        polled.write();
    }
    uint8_t* flags = nullptr;
    const int count = std::min(pickups(flags), static_cast<int>(g_pickupsNear.size()));
    for (int n = 0; n < count; ++n) flags[n * addr::kPickupSize] |= g_pickupsNear[n];
    g_pickupsNear.assign(g_pickupsNear.size(), 0);
}

bool wobbles() { return g_wobble[g.current]; }

void beginViewsFrame() { g_wobble.fill(false); }

bool installViews() {
    return g_startViewWobble.install(addr::fn::StartViewWobble, &startViewWobble, "StartViewWobble");
}

bool makeCurrent(int slot) {
    if (!has(slot)) return false;
    const int target = g.watching[slot] ? watchTarget(slot) : -1;
    switchTo(target >= 0 ? target : slot);
    if (slot == 0 && g.current != 0) g_lastViewPads = Pads::read();
    hideOthersAim();
    moveVisorEffects();
    showRain(g.current);
    // The background picture scrolls by the turn since the camera of the view
    // drawn before: with three views or more those turns, each wrapped to half
    // a turn, did not add up to none and it spun. Each view keeps its own.
    if (g.backdropKnown[g.current]) {
        mem<int32_t>(addr::kBackdropYaw) = g.backdrop[g.current].yaw;
        mem<float>(addr::kBackdropScroll) = g.backdrop[g.current].scroll;
    }
    writeDrawListPlayers();
    if (g.levelView) g.levelView();
    return true;
}

}  // namespace ts2::players
