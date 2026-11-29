#include "core/join_slots.hpp"

#include <algorithm>

namespace ts2 {

void JoinSlots::reset(int maxPlayers) {
    max_ = std::clamp(maxPlayers, 1, kMaxPlayers);
    players_ = 0;
    devices_.fill(kNoDevice);
}

int JoinSlots::join(int device) {
    if (device < 0 || players_ >= max_ || slotOf(device) >= 0) return -1;
    devices_[players_] = device;
    return players_++;
}

bool JoinSlots::leave(int slot) {
    if (slot < 0 || slot >= players_) return false;
    for (int s = slot; s + 1 < players_; ++s) devices_[s] = devices_[s + 1];
    devices_[--players_] = kNoDevice;
    return true;
}

bool JoinSlots::assign(int slot, int device) {
    if (slot < 0 || slot >= players_ || device < 0 || slotOf(device) >= 0) return false;
    devices_[slot] = device;
    return true;
}

int JoinSlots::deviceOf(int slot) const {
    return slot >= 0 && slot < players_ ? devices_[slot] : kNoDevice;
}

int JoinSlots::slotOf(int device) const {
    for (int slot = 0; slot < players_; ++slot)
        if (devices_[slot] == device) return slot;
    return -1;
}

}  // namespace ts2
