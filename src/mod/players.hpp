#pragma once
// The other players' Buzzes.
//
// The game has one Buzz, kept in global variables that its player, camera and
// collision code address directly. Each player past the first therefore has a
// context: a copy of those variables. Once per frame, after the game has run
// its own player functions, each context is put into the game's variables,
// the same functions are run with that player's controls, and the context is
// taken out again. Outside of that, and of drawing a player's view, player
// 1's state is in the game's variables.
//
// A new context is a copy of player 1 at that moment; a player who joins is
// then put at the level's start point. The contexts are dropped when the
// level starts. Each player has his own lives, deaths, pause menu and HUD.
//
// A Buzz whose context is not in the game's variables is drawn from the copy
// of his player object in his context, added to the game's draw list.
//
// Three things the game shares between all Buzzes are kept apart per player:
// - particles that follow Buzz are updated as the player who made them;
// - Buzz's named model nodes (his first-person arms) are set to each
//   player's own values while his code runs and while his Buzz is posed;
// - creatures are made active around every player's camera and are in view
//   when any player sees them, and particles are made near any camera.
//
// A player in first person is not drawn by the game; the other players see
// him: while he is not current his object is marked visible and his
// first-person arms are hidden.

#include "common/config.hpp"

namespace ts2::players {

// Installs the hooks of every players' file (mod/players/shared.hpp lists
// them) and of the levels' own (mod/levels).
bool install(const Config& cfg);

// Returns whether player `slot` has a Buzz: player 1, or a player with a
// context.
bool has(int slot);

// Puts player `slot`'s state into the game's variables and the others' Buzzes
// into the draw list; returns false, changing nothing, when he has no Buzz.
bool makeCurrent(int slot);

// Tells the players that the current player's view has just been drawn; the
// rooms in it are kept for the creatures' visibility, and the pickups near it
// for the pickups' collection.
void viewDrawn();

// Tells the players that every view of the frame has been drawn: a pickup
// near any of the views can be collected.
void viewsDrawn();

// Returns whether this frame's code of the player whose state is current made
// the views wobble (kViewWobble): his view is drawn with the wobble.
bool wobbles();

}  // namespace ts2::players
