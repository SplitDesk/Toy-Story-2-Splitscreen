#pragma once
// The mod's log file, ToyStory2Splitscreen.log next to the .asi. Lines are also
// sent to the debugger output.

#include <string>

#include "common/config.hpp"

namespace ts2::log {

void open(const std::wstring& path);
void setLevel(LogLevel level);
void close();

// Returns whether a line at `level` would be written.
bool enabled(LogLevel level);

// Writes one printf-style line with a time stamp and the level's tag.
void write(LogLevel level, const char* fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;

}  // namespace ts2::log

#define TS2_LOG_ERROR(...) ::ts2::log::write(::ts2::LogLevel::Error, __VA_ARGS__)
#define TS2_LOG_WARN(...)  ::ts2::log::write(::ts2::LogLevel::Warn,  __VA_ARGS__)
#define TS2_LOG_INFO(...)  ::ts2::log::write(::ts2::LogLevel::Info,  __VA_ARGS__)
#define TS2_LOG_DEBUG(...) ::ts2::log::write(::ts2::LogLevel::Debug, __VA_ARGS__)
