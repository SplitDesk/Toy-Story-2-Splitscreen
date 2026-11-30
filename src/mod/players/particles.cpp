// The shared particle pool: particles made and kept near any player's
// camera, each updated as the player who made it.

#include "mod/players/shared.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "common/log.hpp"

namespace ts2::players {
namespace {

using SpawnParticleFn = void*(__cdecl*)(int x, int y, int z, int a, int kind);

// ParticleAdd's arguments are passed through; the tenth is the kind
// (0x40FAE0). One more than it takes is harmless.
using ParticleAddFn = void*(__cdecl*)(int, int, int, int, int, int, int, int, int, int, int, int);

hook::Hook<ParticleAddFn> g_particleAdd;
hook::Hook<SpawnParticleFn> g_spawnParticle;
hook::Hook<VoidFn> g_touchParticles;

// The camera ParticlesUpdate measures the particle it is updating from.
int32_t g_particleCameraX = 0, g_particleCameraY = 0, g_particleCameraZ = 0;

int particleIndex(const void* particle) {
    const uintptr_t at = reinterpret_cast<uintptr_t>(particle);
    if (at < addr::kParticles) return -1;
    const uintptr_t index = (at - addr::kParticles) / addr::kParticleSize;
    return index < addr::kParticleCount ? static_cast<int>(index) : -1;
}

bool g_watchParticles = false;
void watchSite(uintptr_t from, int kind, int x, int y, int z, const void* particle);

// ParticleAdd makes no particle far from kCamera; its first three arguments
// are the place. It is given the camera nearest to the place.
void* __cdecl particleAdd(int a, int b, int c, int d, int e, int f, int g1, int h, int i, int j, int k, int l) {
    Camera& live = mem<Camera>(addr::kCamera);
    const Camera saved = live;
    if (anyOthers()) {
        const Camera* nearest = nearestCamera(a, b, c);
        live.x = nearest->x;
        live.y = nearest->y;
        live.z = nearest->z;
    }
    void* particle = g_particleAdd.original(a, b, c, d, e, f, g1, h, i, j, k, l);
    live = saved;
    if (const int index = particleIndex(particle); index >= 0) {
        g.particleOwner[index] = static_cast<uint8_t>(g.current);
        forgetVisorShot(index);
    }
    if (g_watchParticles) watchSite(TS2_RETURN_ADDRESS(), j, a, b, c, particle);
    return particle;
}

// ParticlesUpdate is about to update a particle. Particles that follow Buzz
// read the game's variables, so each is updated as the player who made it.
// It ends a particle far from the camera: the one nearest to the particle.
void __cdecl particleEntry(hook::Registers* registers) {
    const uint8_t* particle = reinterpret_cast<const uint8_t*>(registers->esi);
    const auto* at = reinterpret_cast<const int32_t*>(particle);
    const Camera* camera = anyOthers() ? nearestCamera(at[0], at[1], at[2]) : &mem<Camera>(addr::kCamera);
    g_particleCameraX = camera->x;
    g_particleCameraY = camera->y;
    g_particleCameraZ = camera->z;
    if (!anyOthers()) return;
    const int index = particleIndex(particle);
    if (index < 0 || *reinterpret_cast<const int16_t*>(particle + addr::kParticleLife) <= 0) return;
    const int owner = g.particleOwner[index];
    switchTo(has(owner) ? owner : 0);
}

// [Debug] WatchParticles: logs each place that makes particles (ParticleAdd
// or SpawnParticle), the first time it makes one and the first time it is
// refused one for being far from every camera.

void watchSite(uintptr_t from, int kind, int x, int y, int z, const void* particle) {
    const bool made = particleIndex(particle) >= 0;
    State::ParticleSite* site = nullptr;
    for (size_t n = 0; n < g.particleSiteCount && !site; ++n)
        if (g.particleSites[n].at == from) site = &g.particleSites[n];
    if (!site && g.particleSiteCount < g.particleSites.size()) {
        site = &g.particleSites[g.particleSiteCount++];
        *site = {from, false, false};
    }
    if (!site) return;
    bool& seen = made ? site->made : site->refused;
    if (seen) return;
    seen = true;
    TS2_LOG_INFO("particle from 0x%08X: kind %d at (%d, %d, %d) as player %d: %s", static_cast<unsigned>(from), kind,
                 x, y, z, g.current + 1, made ? "made" : "far from every camera");
}

void* __cdecl spawnParticle(int x, int y, int z, int a, int kind) {
    void* particle = g_spawnParticle.original(x, y, z, a, kind);
    watchSite(TS2_RETURN_ADDRESS(), kind, x, y, z, particle);
    return particle;
}

// Whether PlayerStep4100F0's distance test is right for `particle` and the
// player in kPlayer: its sum of squares wraps below 0, and so passes, for a
// particle about 1,480,000 or more away. With one player the particles are
// all near him (ParticlesUpdate); with several, one kept near another player
// can be that far (level 5's shots).
bool inTouchRange(const uint8_t* particle) {
    const auto* at = reinterpret_cast<const int32_t*>(particle);
    const Player& player = mem<Player>(addr::kPlayer);
    const int64_t dx = (static_cast<int64_t>(player.x) - at[0]) * 256 >> 13;
    const int64_t dy = (static_cast<int64_t>(player.y) + addr::kTouchRaise - at[1]) * 128 >> 13;
    const int64_t dz = (static_cast<int64_t>(player.z) - at[2]) * 256 >> 13;
    return dx * dx + dy * dy + dz * dz <= INT32_MAX;
}

// The current player touches the particles near him. Those too far for the
// game's distance test (inTouchRange) are not touchable during it. A player
// who is watching touches none.
void __cdecl touchParticles() {
    if (g.watching[g.current]) return;
    std::array<bool, addr::kParticleCount> hidden{};
    for (int n = 0; n < addr::kParticleCount; ++n) {
        uint8_t* particle = reinterpret_cast<uint8_t*>(addr::kParticles + n * addr::kParticleSize);
        if (*reinterpret_cast<const int16_t*>(particle + addr::kParticleLife) <= 0 ||
            !(particle[addr::kParticleTouch] & addr::kParticleTouchable) || inTouchRange(particle))
            continue;
        particle[addr::kParticleTouch] &= static_cast<uint8_t>(~addr::kParticleTouchable);
        hidden[n] = true;
    }
    g_touchParticles.original();
    for (int n = 0; n < addr::kParticleCount; ++n)
        if (hidden[n])
            reinterpret_cast<uint8_t*>(addr::kParticles + n * addr::kParticleSize)[addr::kParticleTouch] |=
                addr::kParticleTouchable;
}

bool installParticleLoop() {
    const hook::Patch32 patches[] = {
        {addr::kParticleCameraX, static_cast<uint32_t>(addr::kCamera), reinterpret_cast<uint32_t>(&g_particleCameraX)},
        {addr::kParticleCameraY, static_cast<uint32_t>(addr::kCamera + 4),
         reinterpret_cast<uint32_t>(&g_particleCameraY)},
        {addr::kParticleCameraZ, static_cast<uint32_t>(addr::kCamera + 8),
         reinterpret_cast<uint32_t>(&g_particleCameraZ)},
    };
    return hook::matches(patches, "particle distance") &&
           hook::installInline(addr::kParticleLoop, &particleEntry, "ParticleLoop") && hook::apply(patches);
}

}  // namespace

// Returns the particle a handle of player `slot` points to, or null.
uint8_t* handleParticle(int slot, uintptr_t handle) {
    const uintptr_t particle = varOf<uint32_t>(slot, handle);
    if (particle < addr::kParticles || particle >= addr::kParticles + addr::kParticleCount * addr::kParticleSize ||
        (particle - addr::kParticles) % addr::kParticleSize != 0)
        return nullptr;
    return reinterpret_cast<uint8_t*>(particle);
}

// Ends the particles a player who goes keeps alive, as the game ends them:
// his aim markers and his glow.
void endPlayerParticles(int slot) {
    for (uintptr_t handle : addr::kAimMarkers) {
        if (uint8_t* particle = handleParticle(slot, handle))
            *reinterpret_cast<int16_t*>(particle + addr::kParticleLife) = 1;
        varOf<uint32_t>(slot, handle) = 0xFFFFFFFF;
    }
    if (uint8_t* glow = handleParticle(slot, addr::kGlowParticle)) {
        *reinterpret_cast<int16_t*>(glow + addr::kParticleLife) = 0;
        glow[addr::kParticleSprite] = 0;
    }
    varOf<uint32_t>(slot, addr::kGlowParticle) = 0xFFFFFFFF;
}

void setParticleOwner(const void* particle, int slot) {
    if (const int index = particleIndex(particle); index >= 0) g.particleOwner[index] = static_cast<uint8_t>(slot);
}

int32_t fewestShots() {
    int32_t fewest = addr::kShotsFull;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (has(slot)) fewest = std::min(fewest, varOf<int32_t>(slot, addr::kShotsLeft));
    return fewest;
}

bool installParticles(bool watchParticles) {
    g_watchParticles = watchParticles;
    if (watchParticles && !g_spawnParticle.install(addr::fn::SpawnParticle, &spawnParticle, "SpawnParticle"))
        return false;
    return installParticleLoop() && g_particleAdd.install(addr::fn::ParticleAdd, &particleAdd, "ParticleAdd") &&
           g_touchParticles.install(addr::fn::PlayerStep4100F0, &touchParticles, "PlayerStep4100F0");
}

}  // namespace ts2::players
