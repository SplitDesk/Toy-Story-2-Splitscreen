#pragma once
// Addresses in toy2.exe (English PC release, see game_version.hpp) that the
// mod uses, by system; each level's own are in game/levels. docs/ADDRESS.md
// lists them with further addresses the mod does not use.
//
// Entries marked [inferred] are deduced from how the game uses them; all
// others are read from the disassembly or from the log of a test. Each place
// the mod hooks or patches is a hook::Code with the instructions expected
// there.

#include "game/addresses/general.hpp"
#include "game/addresses/player.hpp"
#include "game/addresses/world.hpp"
#include "game/addresses/events.hpp"
#include "game/addresses/level_state.hpp"
#include "game/addresses/pause.hpp"
#include "game/addresses/input.hpp"
#include "game/addresses/camera.hpp"
#include "game/addresses/render.hpp"
#include "game/addresses/functions.hpp"
