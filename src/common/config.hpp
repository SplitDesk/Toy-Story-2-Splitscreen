#pragma once
// Settings read from ToyStory2Splitscreen.ini, and the ini helpers they need.

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/pad_layout.hpp"

namespace ts2 {

enum class LogLevel { Error, Warn, Info, Debug };
enum class SplitMode { Auto, Horizontal, Vertical, Grid };

// The mod's settings.
struct Config {
    LogLevel logLevel = LogLevel::Info;
    SplitMode splitMode = SplitMode::Auto;
    // The fewest views a level shows, for testing the split with one device.
    int minViews = 1;
    PadLayout padLayout = PadLayout::defaults();
    // How the players share the timed missions and races (mod/players):
    // coop, everyone helps the player who started one; solo, each plays his
    // own.
    bool coopMissions = true;
    // Logs the changes to the level's collision objects (mod/collision_watch.hpp).
    bool watchCollision = false;
    // Logs hits on creatures and their changes (mod/creature_watch.hpp).
    bool watchCreatures = false;
    // Logs where particles are made from (mod/players.cpp, SpawnParticle).
    bool watchParticles = false;
    // Logs each player's kPlayerSurface when it changes (mod/players/frame.cpp).
    bool watchSurface = false;
    // Logs each PlayerHurt call with where it came from (mod/players/lives.cpp).
    bool watchHurt = false;
    // Game variables (int32) whose changes are logged around each run of the
    // level script (mod/players/script.cpp).
    std::vector<uintptr_t> watchVars;
    // A player who joins appears where player 1 is, for testing; otherwise at
    // the level's start point.
    bool joinOnPlayerOne = false;
};

// Builds a Config from ini text. Unknown or invalid values keep their
// defaults, and each is reported as one line in `warnings` when it is given.
Config configFromIni(std::string_view text, std::string* warnings = nullptr);

// Returns the ini spelling of a split mode ("auto", "horizontal", ...).
const char* splitModeName(SplitMode mode);

// Returns `text` with key=value set in [section]. An existing key line is
// rewritten in place; otherwise the line is added after the section's last
// line, or a new section is appended after a blank line. Names match case-insensitively.
std::string setIniValue(std::string_view text, std::string_view section, std::string_view key,
                        std::string_view value);

// Returns `text` without the key line of [section]. A section left without
// keys goes too, with its comments and the blank line before it.
std::string removeIniValue(std::string_view text, std::string_view section, std::string_view key);

// Returns whether `text` has [section].
bool iniHasSection(std::string_view text, std::string_view section);

}  // namespace ts2
