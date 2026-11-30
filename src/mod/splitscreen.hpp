#pragma once
// The split screen: one view per player while a level runs.
//
// The game draws its picture from the top left of the back buffer and sizes
// everything from one rectangle of its device object. So each view is drawn
// there, at the view's size, by the game's own frame render, and then copied
// to its place on the back buffer; view 1 is drawn last and stays where it
// was drawn. Only the last render flips the screen, waits for the frame time
// and reads the controls. Menus, loading screens and cutscenes are not split.
// The HUD and other 2D sprites keep their 4:3 shape in a view.
//
// A view whose player has a Buzz (mod/players.hpp) is drawn with that
// player's state in the game's variables, so it follows him with the game's
// own camera. A view without one (Split.MinViews) shows player 1's camera
// turned around Buzz by an angle changed with CameraLeft and CameraRight.

#include "common/config.hpp"

namespace ts2::split {

// Hooks the frame render, the end of the scene, the frame pump, the sprite
// draw and the pickups' turn.
bool install(const Config& cfg);

// The sprites queued while an owner is set are that player's 2D: they are
// drawn only in his view of the next frame render. -1 ends it.
void setSpriteOwner(int slot);

}  // namespace ts2::split
