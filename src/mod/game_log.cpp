#include "mod/game_log.hpp"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "common/log.hpp"
#include "game/addresses.hpp"
#include "hook/hook.hpp"

namespace ts2::gamelog {
namespace {

using namespace game;

using PrintfFn = void(__cdecl*)(const char* fmt, ...);
using D3DErrorFn = void(__cdecl*)(const char* call, HRESULT result);

hook::Hook<PrintfFn> g_log, g_fatal, g_warn, g_debugPrint;
hook::Hook<D3DErrorFn> g_d3dError;

// Formats a game message into `out` without its trailing line breaks.
void format(char* out, size_t size, const char* fmt, va_list args) {
    int n = std::vsnprintf(out, size, fmt, args);
    if (n < 0) n = 0;
    if (static_cast<size_t>(n) >= size) n = static_cast<int>(size) - 1;
    while (n > 0 && (out[n - 1] == '\n' || out[n - 1] == '\r')) out[--n] = '\0';
}

#define TS2_FORMAT_MESSAGE(buffer) \
    char buffer[1024];             \
    va_list args;                  \
    va_start(args, fmt);           \
    format(buffer, sizeof buffer, fmt, args); \
    va_end(args)

void __cdecl gameLog(const char* fmt, ...) {
    TS2_FORMAT_MESSAGE(text);
    TS2_LOG_DEBUG("game: %s", text);
    g_log.original("%s", text);
}

// The game repeats some messages many times in a row (one per limb vertex
// while a level loads), so a repeated message is counted instead of written.
void __cdecl gameDebugPrint(const char* fmt, ...) {
    static char last[1024];
    static int repeats = 0;
    TS2_FORMAT_MESSAGE(text);
    if (std::strcmp(text, last) == 0) {
        ++repeats;
    } else {
        if (repeats) TS2_LOG_WARN("game: (last message %d more times)", repeats);
        repeats = 0;
        std::strcpy(last, text);
        TS2_LOG_WARN("game: %s", text);
    }
    g_debugPrint.original("%s", text);
}

void __cdecl gameWarn(const char* fmt, ...) {
    TS2_FORMAT_MESSAGE(text);
    TS2_LOG_ERROR("game warning: %s", text);
    g_warn.original("%s", text);
}

void __cdecl gameFatal(const char* fmt, ...) {
    TS2_FORMAT_MESSAGE(text);
    if (text[0]) TS2_LOG_ERROR("game fatal error: %s", text);
    g_fatal.original(text[0] ? "%s" : "", text);
}

void __cdecl d3dError(const char* call, HRESULT result) {
    TS2_LOG_ERROR("game Direct3D error 0x%08lX: %s", static_cast<unsigned long>(result), call);
    g_d3dError.original(call, result);
}

}  // namespace

bool install() {
    return g_log.install(addr::fn::GameLog, &gameLog, "GameLog") &&
           g_debugPrint.install(addr::fn::GameDebugPrint, &gameDebugPrint, "GameDebugPrint") &&
           g_warn.install(addr::fn::GameWarn, &gameWarn, "GameWarn") &&
           g_fatal.install(addr::fn::GameFatal, &gameFatal, "GameFatal") &&
           g_d3dError.install(addr::fn::D3DError, &d3dError, "D3DError");
}

}  // namespace ts2::gamelog
