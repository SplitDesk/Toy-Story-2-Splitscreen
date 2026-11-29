#pragma once
// The builds of toy2.exe the mod supports. The addresses in src/game/ hold
// for one exact build, so the mod checks the running exe before it patches
// anything and stays inactive on an unknown build.

#include <cstdint>

namespace ts2::game {

// A build, identified by fields of its PE headers.
struct KnownBuild {
    const char* name;
    uint32_t peTimestamp;   // IMAGE_FILE_HEADER::TimeDateStamp
    uint32_t sizeOfImage;   // IMAGE_OPTIONAL_HEADER::SizeOfImage
    uint32_t entryPointRva; // IMAGE_OPTIONAL_HEADER::AddressOfEntryPoint
};

// The English PC release: toy2.exe, 1,290,290 bytes, linked 1999-10-29,
// SHA-256 023eb6a9459443b34d24cf685591bfeb3b95e1acf579405f6d8fa4407ccbdaf0.
inline constexpr KnownBuild kEnglishRetail = {"English PC (Oct 1999)", 0x381979B4, 0x00A7F000, 0x000CFC6C};

// Returns the running exe's build, or nullptr when it is not supported.
const KnownBuild* detectBuild();

}  // namespace ts2::game
