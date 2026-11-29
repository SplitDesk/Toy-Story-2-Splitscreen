// Level 1's own rules: the tin robot fights a player in its zone.

#include "mod/levels/levels.hpp"

#include <cstdint>

#include "game/addresses/camera.hpp"
#include "game/levels/level1.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::mem;
using game::Player;
namespace addr = game::addr;
namespace level1 = game::addr::level1;

template <typename T>
T field(const uint8_t* base, uint32_t offset) {
    return *reinterpret_cast<const T*>(base + offset);
}

int32_t sine(int32_t index) { return mem<int16_t>(addr::kSinTable + 2 * static_cast<uint32_t>(index)); }

// (at - home) >> 5, wrapping as the game's 32-bit sub and sar.
uint32_t fromHome(int32_t at, uint32_t home) {
    return static_cast<uint32_t>(static_cast<int32_t>(static_cast<uint32_t>(at) - home) >> 5);
}

}  // namespace

// The robot's zone test (0x416C55..0x416CF3) for player `slot`, in the game's
// 32-bit arithmetic.
bool level1InZone(const uint8_t* creature, int slot) {
    if (!boss::isUpdate(creature, level1::kRobotUpdate)) return true;
    const auto* def = field<const uint8_t*>(creature, addr::kCreatureDef);
    const int32_t angle = field<int16_t>(def, level1::kZoneAngle);
    const uint32_t s = static_cast<uint32_t>(sine(angle * 8) >> 2);
    const uint32_t c = static_cast<uint32_t>(sine((angle * 8 + 0x400) & 0xFFF) >> 2);
    const int32_t halfX = field<int16_t>(def, level1::kZoneHalfX) << 8;
    const int32_t halfZ = field<int16_t>(def, level1::kZoneHalfZ) << 8;
    const Player& player = players::varOf<Player>(slot, addr::kPlayer);
    const uint32_t dx = fromHome(player.x, field<uint32_t>(creature, level1::kHomeX));
    const uint32_t dz = fromHome(player.z, field<uint32_t>(creature, level1::kHomeZ));
    const uint32_t across = static_cast<uint32_t>((static_cast<int32_t>(c * dx - s * dz) >> 7) + halfX);
    const uint32_t along = static_cast<uint32_t>((static_cast<int32_t>(c * dz + s * dx) >> 7) + halfZ);
    return across < static_cast<uint32_t>(2 * halfX) && along < static_cast<uint32_t>(2 * halfZ);
}

}  // namespace ts2::levels
