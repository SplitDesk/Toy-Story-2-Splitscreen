#pragma once
// Copies the game's own messages to the mod's log: its log lines, debugger
// output, Direct3D errors, warnings and fatal errors.

namespace ts2::gamelog {

// Hooks the game's message functions.
bool install();

}  // namespace ts2::gamelog
