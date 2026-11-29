#pragma once
// A diagnostic for the level's creatures. With [Debug] WatchCreatures=1 every
// hit on a creature (CreatureHit) is logged with the player whose code made
// it and the creature's fields before and after, when a model node the level
// script sets starts and stops changing (with the code that sets it), every
// creature event
// (CreatureEvent) with the player whose code raised it, and every change of
// the player a creature's update runs as; once a frame, a creature
// record that joins or leaves the active list, or whose state, type, health,
// definition and its flags (for a creature hit before) or the int16 fields
// at +0x70 and +0x7C change, is logged too.

#include <cstdint>

namespace ts2::creaturewatch {

// Hooks CreatureHit, CreatureEvent and LevelScript.
bool install();

// Tells the watch that the game set model node `node`'s scale (kind 0),
// rotation (1) or position (2), from the code before `site`.
void nodeSet(int kind, int node, int x, int y, int z, uintptr_t site);

// Compares the creature records with the last frame's. Called once a level
// frame, after the world and player 1's steps. Does nothing unless installed.
void frame(int currentPlayer);

// Tells the watch which player's code is running.
void setPlayer(int player);

// Tells the watch that `creature`'s update runs as `player`.
void updatedAs(const void* creature, int player);

}  // namespace ts2::creaturewatch
