#pragma once
// The players of a game and the device each one uses.
//
// Every device is treated the same, the keyboard included. A player joins by
// pressing a button on a device nobody uses yet and takes the first free
// slot; the first to join is player 1. When a player leaves, the players
// after him move up one slot. A player keeps his slot when his device goes
// away, and another device can take it over.

#include <array>

#include "core/limits.hpp"

namespace ts2 {

class JoinSlots {
public:
    static constexpr int kNoDevice = -1;

    // Empties every slot and offers `maxPlayers` of them.
    void reset(int maxPlayers);

    // Joins `device` (0 and up) and returns its slot, or -1 when the game is
    // full or the device is already in use.
    int join(int device);

    // Removes the player in `slot`.
    bool leave(int slot);

    // Gives the player in `slot` `device`, which nobody uses.
    bool assign(int slot, int device);

    // Returns the number of players.
    int players() const { return players_; }

    // Returns the device of `slot`, kNoDevice when the slot is empty.
    int deviceOf(int slot) const;

    // Returns the slot `device` plays in, or -1.
    int slotOf(int device) const;

private:
    int max_ = kMaxPlayers;
    int players_ = 0;
    std::array<int, kMaxPlayers> devices_{};
};

}  // namespace ts2
