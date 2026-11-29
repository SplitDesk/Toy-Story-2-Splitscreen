// Positioned sounds, each heard from the player nearest to it.

#include "mod/players/shared.hpp"

#include <cstring>

namespace ts2::players {
namespace {

using SoundAtFn = int(__cdecl*)(int sample, int a, int b, const int32_t* at);
using SoundAtObjectFn = int(__cdecl*)(int a, int sample, int b, int c, const int32_t* at, int d);

hook::Hook<SoundAtFn> g_soundAt;
hook::Hook<SoundAtObjectFn> g_soundAtObject;

// A positioned sound is measured from the listener, the camera last given to
// SetViewCamera: it is the camera of the player nearest to the sound while it
// starts, so each player hears the sounds around him (his own, the pickups he
// takes, the characters near him) as the game's one player would.
template <typename Play>
int withNearestListener(const int32_t* at, Play play) {
    if (!at || !anyOthers()) return play();
    int nearest = -1;
    int64_t best = INT64_MAX;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!has(slot) || g.watching[slot]) continue;
        const Player& p = varOf<Player>(slot, addr::kPlayer);
        const int64_t dx = p.x - at[0], dy = p.y - at[1], dz = p.z - at[2];
        const int64_t d = dx * dx + dy * dy + dz * dz;
        if (d < best) {
            best = d;
            nearest = slot;
        }
    }
    if (nearest < 0) return play();
    const Camera listener = varOf<Camera>(nearest, addr::kCamera);
    const Camera before = mem<Camera>(addr::kViewCamera);
    if (std::memcmp(&listener, &before, sizeof listener) == 0) return play();
    const auto SetViewCamera = reinterpret_cast<SetViewCameraFn>(addr::fn::SetViewCamera);
    SetViewCamera(&listener);
    const int result = play();
    SetViewCamera(&before);
    return result;
}

int __cdecl soundAt(int sample, int a, int b, const int32_t* at) {
    return withNearestListener(at, [&] { return g_soundAt.original(sample, a, b, at); });
}

int __cdecl soundAtObject(int a, int sample, int b, int c, const int32_t* at, int d) {
    return withNearestListener(at, [&] { return g_soundAtObject.original(a, sample, b, c, at, d); });
}

}  // namespace

bool installSound() {
    return g_soundAt.install(addr::fn::SoundAt, &soundAt, "SoundAt") &&
           g_soundAtObject.install(addr::fn::SoundAtObject, &soundAtObject, "SoundAtObject");
}

}  // namespace ts2::players
