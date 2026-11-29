// The mod's entry point. An ASI loader loads the mod into toy2.exe before
// the game's WinMain runs.

#include <windows.h>

#include <string>

#include "common/config.hpp"
#include "common/ini_file.hpp"
#include "common/log.hpp"
#include "common/version.hpp"
#include "core/limits.hpp"
#include "game/game_version.hpp"
#include "hook/hook.hpp"
#include "mod/collision_watch.hpp"
#include "mod/creature_watch.hpp"
#include "mod/crash_log.hpp"
#include "mod/game_log.hpp"
#include "mod/input.hpp"
#include "mod/players.hpp"
#include "mod/splitscreen.hpp"

namespace {

HMODULE g_module = nullptr;
ts2::Config g_config;

// The path of `fileName` in the mod's folder.
std::wstring siblingPath(const wchar_t* fileName) {
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(g_module, buf, MAX_PATH);
    std::wstring path(buf, n);
    size_t slash = path.find_last_of(L"\\/");
    return path.substr(0, slash + 1) + fileName;
}

// Opens the log, reads the settings, checks the game build and installs the
// hooks. The game is single-threaded at this point.
void startup() {
    ts2::log::open(siblingPath(L"ToyStory2Splitscreen.log"));
    TS2_LOG_INFO("ToyStory2Splitscreen %s loading (up to %d players)", ts2::kVersion, ts2::kMaxPlayers);

    std::string warnings;
    const std::string ini = ts2::readTextFile(siblingPath(L"ToyStory2Splitscreen.ini"));
    if (ini.empty()) TS2_LOG_WARN("ToyStory2Splitscreen.ini not found, using defaults");
    g_config = ts2::configFromIni(ini, &warnings);
    ts2::log::setLevel(g_config.logLevel);
    for (size_t pos = 0; pos < warnings.size();) {
        size_t nl = warnings.find('\n', pos);
        TS2_LOG_WARN("config: %s", warnings.substr(pos, nl - pos).c_str());
        pos = nl + 1;
    }

    ts2::crashlog::install(g_module);

    const ts2::game::KnownBuild* build = ts2::game::detectBuild();
    if (!build) {
        TS2_LOG_ERROR("Unsupported toy2.exe build - mod disabled. See README for the supported version.");
        return;
    }
    TS2_LOG_INFO("Game build: %s", build->name);

    if (!ts2::gamelog::install() || !ts2::input::install(g_config) || !ts2::players::install(g_config) ||
        !ts2::split::install(g_config)) {
        TS2_LOG_ERROR("Hook setup failed, mod disabled");
        return;
    }
    if (g_config.watchCreatures && !ts2::creaturewatch::install()) {
        TS2_LOG_ERROR("Creature watch setup failed, mod disabled");
        return;
    }
    if (g_config.watchCollision && !ts2::collisionwatch::install()) {
        TS2_LOG_ERROR("Collision watch setup failed, mod disabled");
        return;
    }
    if (!ts2::hook::enableAll()) return;
    TS2_LOG_INFO("Ready");
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            g_module = module;
            DisableThreadLibraryCalls(module);
            startup();
            break;
        case DLL_PROCESS_DETACH:
            ts2::hook::shutdown();
            ts2::log::close();
            break;
    }
    return TRUE;
}
