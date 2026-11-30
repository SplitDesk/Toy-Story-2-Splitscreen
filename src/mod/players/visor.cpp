// A player aiming in first person (visor view), as the other players see
// him. The game starts the laser at the first-person arm only the aiming
// player sees, just before his camera (kHand); seen from outside it floats
// by his head. In the other players' views his glow is drawn at his hand,
// where the game puts it out of first person, and each of his shots starts
// there and joins its own path over kShotBlendTicks. Turning in first person
// he stands, as he does when the camera buttons turn him, instead of in the
// moving animation with no speed.

#include "mod/players/shared.hpp"

#include <array>
#include <cstdint>
#include <iterator>

namespace ts2::players {
namespace {

using ModelPointFn = void(__cdecl*)(int32_t* point, const void* object, int bone);
using ParticleAddFn = void*(__cdecl*)(int, int, int, int, int, int, int, int, int, int, int, int);

// The ticks over which a shot seen by the other players moves from his hand
// onto its own path (the mod's choice).
constexpr int32_t kShotBlendTicks = 0x10;

using Offset = std::array<int32_t, 3>;

// Each player's hand less his kHand while he aims in first person.
std::array<Offset, kMaxPlayers> g_hand{};
std::array<bool, kMaxPlayers> g_handKnown{};

// The shots made in first person, by particle: their maker, his hand's
// offset when he fired, and the ticks left until they are on their path.
struct Shot {
    int owner = -1;
    Offset offset{};
    int32_t ticksLeft = 0;
};
std::array<Shot, addr::kParticleCount> g_shots{};

// The particles moved for the view being drawn, and by how much.
struct Moved {
    uint8_t* particle;
    Offset offset;
};
std::array<Moved, addr::kParticleCount + kMaxPlayers> g_moved{};
size_t g_movedCount = 0;

std::array<ParticleAddFn, std::size(addr::kShotCallsAt)> g_shotCall{};

// The actions PlayerPostUpdate's move test reads (kMoveTest).
uint8_t g_moveActions = 0;

uint8_t* poolParticle(int index) {
    return reinterpret_cast<uint8_t*>(addr::kParticles + static_cast<uint32_t>(index) * addr::kParticleSize);
}

void move(uint8_t* particle, const Offset& offset) {
    if (!particle || *reinterpret_cast<const int16_t*>(particle + addr::kParticleLife) <= 0) return;
    auto* at = reinterpret_cast<int32_t*>(particle);
    for (int n = 0; n < 3; ++n) at[n] += offset[n];
    if (g_movedCount < g_moved.size()) g_moved[g_movedCount++] = {particle, offset};
}

// PlayerPostUpdate has placed kHand. In first person, where his hand is.
void __cdecl handPlaced(hook::Registers*) {
    const int slot = g.current;
    g_handKnown[slot] = anyOthers() && mem<int32_t>(addr::kCameraMode) != 0;
    if (!g_handKnown[slot]) return;
    int32_t hand[3] = {addr::kHandOffset[0], addr::kHandOffset[1], addr::kHandOffset[2]};
    game_fn<ModelPointFn>(addr::fn::ModelPoint)(hand, &mem<Player>(addr::kPlayer), addr::kHandBone);
    const auto* at = reinterpret_cast<const int32_t*>(addr::kHand);
    for (int n = 0; n < 3; ++n) g_hand[slot][n] = hand[n] - at[n];
}

// PlayerPostUpdate is about to test whether a direction is held. In first
// person, with other players to see him, the directions only turn Buzz.
void __cdecl moveTest(hook::Registers*) {
    g_moveActions = mem<uint8_t>(addr::kPadActions);
    if (anyOthers() && mem<int32_t>(addr::kCameraMode) != 0)
        g_moveActions &= static_cast<uint8_t>(~addr::kMoveDirections);
}

template <size_t N>
void* __cdecl shot(int a, int b, int c, int d, int e, int f, int g1, int h, int i, int j, int k, int l) {
    void* particle = g_shotCall[N](a, b, c, d, e, f, g1, h, i, j, k, l);
    const auto at = reinterpret_cast<uintptr_t>(particle);
    if (g_handKnown[g.current] && at >= addr::kParticles &&
        at < addr::kParticles + addr::kParticleCount * addr::kParticleSize)
        g_shots[(at - addr::kParticles) / addr::kParticleSize] = {g.current, g_hand[g.current], kShotBlendTicks};
    return particle;
}

}  // namespace

void forgetVisorShot(int index) {
    if (index >= 0 && index < addr::kParticleCount) g_shots[index] = {};
}

void forgetVisor() {
    g_handKnown.fill(false);
    g_shots.fill({});
}

void visorFrame() {
    const int32_t ticks = mem<int32_t>(addr::kFrameTicks);
    for (Shot& s : g_shots)
        if (s.owner >= 0 && (s.ticksLeft -= ticks) <= 0) s = {};
}

void moveVisorEffects() {
    g_movedCount = 0;
    if (!anyOthers()) return;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current && has(slot) && g_handKnown[slot])
            move(handleParticle(slot, addr::kGlowParticle), g_hand[slot]);
    for (int index = 0; index < addr::kParticleCount; ++index) {
        const Shot& s = g_shots[index];
        if (s.owner < 0 || s.owner == g.current) continue;
        Offset part;
        for (int n = 0; n < 3; ++n) part[n] = s.offset[n] / kShotBlendTicks * s.ticksLeft;
        move(poolParticle(index), part);
    }
}

void restoreVisorEffects() {
    for (size_t m = 0; m < g_movedCount; ++m) {
        auto* at = reinterpret_cast<int32_t*>(g_moved[m].particle);
        for (int n = 0; n < 3; ++n) at[n] -= g_moved[m].offset[n];
    }
    g_movedCount = 0;
}

bool installVisor() {
    static constexpr ParticleAddFn kShots[] = {&shot<0>, &shot<1>};
    static_assert(std::size(kShots) == std::size(addr::kShotCallsAt));
    const hook::Patch32 patches[] = {
        {addr::kMoveTest, static_cast<uint32_t>(addr::kPadActions), reinterpret_cast<uint32_t>(&g_moveActions)},
    };
    if (!hook::installInline(addr::kHandPlaced, &handPlaced, "HandPlaced") || !hook::matches(patches, "move test") ||
        !hook::installInline(addr::kMoveTestBefore, &moveTest, "MoveTest") || !hook::apply(patches))
        return false;
    for (size_t n = 0; n < std::size(addr::kShotCallsAt); ++n) {
        uintptr_t previous = 0;
        if (!hook::codeMatches(addr::kShotCall[n], "laser shot call") ||
            !hook::redirectCall(addr::kShotCallsAt[n], reinterpret_cast<void*>(kShots[n]), &previous, "laser shot"))
            return false;
        g_shotCall[n] = reinterpret_cast<ParticleAddFn>(previous);
    }
    return true;
}

}  // namespace ts2::players
