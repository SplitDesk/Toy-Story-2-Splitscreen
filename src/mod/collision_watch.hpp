#pragma once
// A diagnostic for the level's shared collision objects. With
// [Debug] WatchCollision=1 the movable collision objects and the collision
// instances are compared at each phase of the level frame, and every dword
// that changed is logged with the phase that changed it. The first movable
// object whose flags change in play is then watched with the CPU's debug
// registers: each game instruction that reads or writes its flags or contact
// field, or writes its position, is logged once per phase with a count.

namespace ts2::collisionwatch {

// Hooks the world update, which splits the first player's part of the frame
// from the world's.
bool install();

// Logs what changed in the phase that ends here, and starts `phase`. Does
// nothing unless installed.
void enter(const char* phase);

}  // namespace ts2::collisionwatch
