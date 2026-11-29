#pragma once
// Memory at a low address (below 0x10000000), for buffers the mod moves out
// of the exe when a game structure keeps only part of an address.

#include <cstddef>
#include <cstdint>

namespace ts2::lowmem {

// Returns `size` zeroed read/write bytes below 0x10000000, or nullptr when
// there is no room that low.
uint8_t* alloc(size_t size);

}  // namespace ts2::lowmem
