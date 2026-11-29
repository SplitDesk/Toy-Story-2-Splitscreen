#pragma once
// Limits shared by every part of the mod.

namespace ts2 {

// The most players in one game: join slots, views and cameras. Code treats
// players as a list and never assumes a fixed count.
inline constexpr int kMaxPlayers = 8;

}  // namespace ts2
