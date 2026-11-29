// The mod's version, written to the log at startup and to the .asi's version
// resource (src/mod/version.rc). The resource compiler reads this file too:
// it uses an include guard rather than #pragma once, and its C++ is hidden
// from the resource compiler (RC_INVOKED).
#ifndef TS2_COMMON_VERSION_HPP
#define TS2_COMMON_VERSION_HPP

#define TS2_VERSION_MAJOR 0
#define TS2_VERSION_MINOR 1
#define TS2_VERSION_PATCH 0
// The same version as text; the resource compiler joins no strings.
#define TS2_VERSION_TEXT "0.1.0"

#ifndef RC_INVOKED

#include <string_view>

#define TS2_VERSION_DIGITS_(n) #n
#define TS2_VERSION_DIGITS(n) TS2_VERSION_DIGITS_(n)
#define TS2_VERSION_FROM_NUMBERS                                                       \
    TS2_VERSION_DIGITS(TS2_VERSION_MAJOR) "." TS2_VERSION_DIGITS(TS2_VERSION_MINOR) "." \
        TS2_VERSION_DIGITS(TS2_VERSION_PATCH)
static_assert(std::string_view(TS2_VERSION_TEXT) == TS2_VERSION_FROM_NUMBERS,
              "TS2_VERSION_TEXT must match the version numbers");

namespace ts2 {

inline constexpr const char* kVersion = TS2_VERSION_TEXT;

}  // namespace ts2

#endif  // RC_INVOKED

#endif  // TS2_COMMON_VERSION_HPP
