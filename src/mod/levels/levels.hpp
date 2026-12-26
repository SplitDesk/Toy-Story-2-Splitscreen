#pragma once
// Every level the mod knows, in one list: what the mod knows of its script
// (game/levels) and its own hooks (mod/levels, a file per level that has
// any). A new level is one line in kLevels.

#include <cstddef>
#include <cstdint>
#include <span>

#include "game/addresses/player.hpp"
#include "game/levels/boss1.hpp"
#include "game/levels/boss2.hpp"
#include "game/levels/boss3.hpp"
#include "game/levels/boss4.hpp"
#include "game/levels/boss5.hpp"
#include "game/levels/level1.hpp"
#include "game/levels/level2.hpp"
#include "game/levels/level4.hpp"
#include "game/levels/level5.hpp"
#include "game/levels/level7.hpp"
#include "game/levels/level8.hpp"
#include "game/levels/level10.hpp"
#include "game/levels/level11.hpp"
#include "game/levels/level13.hpp"
#include "game/levels/level14.hpp"

namespace ts2::levels {

using game::addr::AreaSection;
using game::addr::OwnedEvent;

bool installLevel1();
bool level1InZone(const uint8_t* creature, int slot);
bool installLevel2();
bool level2InZone(const uint8_t* creature, int slot);
bool installLevel4();
bool level4InZone(const uint8_t* creature, int slot);
bool installLevel5();
bool level5InZone(const uint8_t* creature, int slot);
bool installLevel7();
bool level7InZone(const uint8_t* creature, int slot);
bool installLevel8();
bool level8InZone(const uint8_t* creature, int slot);
bool installLevel10();
bool level10InZone(const uint8_t* creature, int slot);
bool installLevel11();
bool level11InZone(const uint8_t* creature, int slot);
void level11View();
bool installLevel13();
void level13View();
bool installLevel14();
bool installBoss1();
bool installBoss2();
bool installBoss3();
bool installBoss4();
bool installBoss5();

struct Level {
    int number;                                  // the game's kLevel
    std::span<const AreaSection> areaSections;
    std::span<const OwnedEvent> ownedEvents;
    bool (*install)();                           // its own hooks; null when it has none
    // Variables of its script that only the player's own code uses, kept per
    // player as kPlayerState is while it is played.
    std::span<const game::addr::Block> playerVars = {};
    // Called before each view is drawn, as that view's player; null when it
    // has nothing to set per view.
    void (*view)() = nullptr;
    // Whether player `slot` is in the zone of a creature whose update leaves
    // off its fight outside one; true for every other creature. The update
    // runs as the nearest player in the zone. Null when no creature has one.
    bool (*inZone)(const uint8_t* creature, int slot) = nullptr;
};

// In the order the levels are played (kLevelOrder): boss 1 is the game's
// level 6, boss 2 its level 3, boss 3 its level 9, boss 4 its level 12, boss 5 its level 15.
inline constexpr Level kLevels[] = {
    {1, game::addr::level1::kAreaSections, game::addr::level1::kOwnedEvents, installLevel1, {}, nullptr, level1InZone},
    {2, {}, game::addr::level2::kOwnedEvents, installLevel2, {}, nullptr, level2InZone},
    {6, {}, {}, installBoss1},
    {4, {}, game::addr::level4::kOwnedEvents, installLevel4, game::addr::level4::kPlayerVars, nullptr, level4InZone},
    {5, {}, game::addr::level5::kOwnedEvents, installLevel5, {}, nullptr, level5InZone},
    {3, {}, {}, installBoss2},
    {7, {}, game::addr::level7::kOwnedEvents, installLevel7, {}, nullptr, level7InZone},
    {8, game::addr::level8::kAreaSections, game::addr::level8::kOwnedEvents, installLevel8, {}, nullptr,
     level8InZone},
    {9, {}, {}, installBoss3},
    {10, game::addr::level10::kAreaSections, game::addr::level10::kOwnedEvents, installLevel10,
     game::addr::level10::kPlayerVars, nullptr, level10InZone},
    {11, game::addr::level11::kAreaSections, game::addr::level11::kOwnedEvents, installLevel11, {},
     level11View, level11InZone},
    {12, {}, {}, installBoss4},
    {13, {}, game::addr::level13::kOwnedEvents, installLevel13, {}, level13View},
    {14, {}, game::addr::level14::kOwnedEvents, installLevel14},
    {15, {}, {}, installBoss5},
};

// The most owned events one level has.
inline constexpr size_t kMaxOwnedEvents = 4;

// Returns the game's level `number`, or null when the mod knows nothing of
// its script.
constexpr const Level* findLevel(int number) {
    for (const Level& level : kLevels)
        if (level.number == number) return &level;
    return nullptr;
}

constexpr bool fitsOwnedEvents() {
    for (const Level& level : kLevels)
        if (level.ownedEvents.size() > kMaxOwnedEvents) return false;
    return true;
}
static_assert(fitsOwnedEvents(), "a level has more owned events than kMaxOwnedEvents");

// The most bytes of player variables one level has.
inline constexpr size_t kMaxPlayerVarBytes = 0x10;

constexpr bool fitsPlayerVars() {
    for (const Level& level : kLevels) {
        size_t size = 0;
        for (const game::addr::Block& b : level.playerVars) size += b.size;
        if (size > kMaxPlayerVarBytes) return false;
    }
    return true;
}
static_assert(fitsPlayerVars(), "a level has more player variables than kMaxPlayerVarBytes");

// Installs every level's own hooks.
inline bool install() {
    for (const Level& level : kLevels)
        if (level.install && !level.install()) return false;
    return true;
}

}  // namespace ts2::levels
