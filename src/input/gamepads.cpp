// SDL3 is loaded at run time from SDL3.dll, so it can be replaced or updated
// and the mod still runs, keyboard only, without it. Only SDL's headers are
// used; nothing is linked.
//
// SDL runs on a thread of its own: refreshing the pads can block for longer
// than a frame. The thread keeps a snapshot of every pad's state, and
// update() copies the latest one for the game's thread to read.

#include "input/gamepads.hpp"

#include <SDL3/SDL.h>

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <mutex>
#include <string>

#include "common/log.hpp"

namespace ts2::gamepads {
namespace {

static_assert(padinput::kButtons == SDL_GAMEPAD_BUTTON_COUNT, "padinput follows SDL_GamepadButton");

// The oldest SDL3 that has every function below with these signatures.
constexpr int kMinVersion = SDL_VERSIONNUM(3, 2, 0);

struct Api {
    decltype(&SDL_GetVersion) GetVersion;
    decltype(&SDL_SetHint) SetHint;
    decltype(&SDL_Init) Init;
    decltype(&SDL_Quit) Quit;
    decltype(&SDL_GetError) GetError;
    decltype(&SDL_free) Free;
    decltype(&SDL_PumpEvents) PumpEvents;
    decltype(&SDL_PollEvent) PollEvent;
    decltype(&SDL_GetGamepads) GetGamepads;
    decltype(&SDL_OpenGamepad) OpenGamepad;
    decltype(&SDL_CloseGamepad) CloseGamepad;
    decltype(&SDL_GetGamepadName) GetGamepadName;
    decltype(&SDL_UpdateGamepads) UpdateGamepads;
    decltype(&SDL_GetGamepadButton) GetGamepadButton;
    decltype(&SDL_GetGamepadAxis) GetGamepadAxis;
};
Api sdl{};
HMODULE g_dll = nullptr;

// One pad's state as the thread last read it.
struct PadState {
    PadInputs held = 0;
    float leftX = 0, leftY = 0;
};

// The snapshot: each pad number's state, and whether a pad is connected there.
struct Snapshot {
    std::array<bool, kMaxPads> connected{};
    std::array<PadState, kMaxPads> pads{};
};

// The open pads by number; a free number has no handle.
struct Pad {
    SDL_JoystickID id = 0;
    SDL_Gamepad* handle = nullptr;
};
using Pads = std::array<Pad, kMaxPads>;

// The thread is a plain Win32 thread: a std::thread still running when the
// mod unloads with the process would end it with std::terminate.
struct State {
    HANDLE thread = nullptr;
    std::atomic<bool> stop{false};
    std::mutex lock;
    Snapshot shared;  // written by the thread, under `lock`
    Snapshot front;   // the game thread's copy
    bool ready = false;
};
State g;

template <typename T>
bool bind(T& slot, const char* name) {
    slot = reinterpret_cast<T>(reinterpret_cast<void*>(GetProcAddress(g_dll, name)));
    if (!slot) TS2_LOG_WARN("SDL3.dll is missing %s", name);
    return slot != nullptr;
}

// Loads SDL3.dll from the mod's folder (the ASI loader also allows a
// "scripts" subfolder), otherwise through the normal search, which starts
// with the game's folder.
HMODULE loadNextToMod() {
    HMODULE self = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&loadNextToMod), &self)) {
        wchar_t path[MAX_PATH];
        DWORD n = GetModuleFileNameW(self, path, MAX_PATH);
        if (n > 0 && n < MAX_PATH) {
            std::wstring p(path, n);
            p = p.substr(0, p.find_last_of(L"\\/") + 1) + L"SDL3.dll";
            if (HMODULE h = LoadLibraryExW(p.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH)) return h;
        }
    }
    return LoadLibraryW(L"SDL3.dll");
}

bool loadSdl() {
    g_dll = loadNextToMod();
    if (!g_dll) {
        TS2_LOG_WARN("SDL3.dll not found next to the game - gamepads disabled, keyboard still works");
        return false;
    }
    bool ok = true;
    ok &= bind(sdl.GetVersion, "SDL_GetVersion");
    ok &= bind(sdl.SetHint, "SDL_SetHint");
    ok &= bind(sdl.Init, "SDL_Init");
    ok &= bind(sdl.Quit, "SDL_Quit");
    ok &= bind(sdl.GetError, "SDL_GetError");
    ok &= bind(sdl.Free, "SDL_free");
    ok &= bind(sdl.PumpEvents, "SDL_PumpEvents");
    ok &= bind(sdl.PollEvent, "SDL_PollEvent");
    ok &= bind(sdl.GetGamepads, "SDL_GetGamepads");
    ok &= bind(sdl.OpenGamepad, "SDL_OpenGamepad");
    ok &= bind(sdl.CloseGamepad, "SDL_CloseGamepad");
    ok &= bind(sdl.GetGamepadName, "SDL_GetGamepadName");
    ok &= bind(sdl.UpdateGamepads, "SDL_UpdateGamepads");
    ok &= bind(sdl.GetGamepadButton, "SDL_GetGamepadButton");
    ok &= bind(sdl.GetGamepadAxis, "SDL_GetGamepadAxis");
    if (!ok) {
        TS2_LOG_WARN("SDL3.dll is not a usable SDL 3 build - gamepads disabled");
        FreeLibrary(g_dll);
        g_dll = nullptr;
        return false;
    }
    const int v = sdl.GetVersion();
    if (v < kMinVersion) {
        TS2_LOG_WARN("SDL3.dll is version %d.%d.%d, need 3.2.0 or newer - gamepads disabled",
                     SDL_VERSIONNUM_MAJOR(v), SDL_VERSIONNUM_MINOR(v), SDL_VERSIONNUM_MICRO(v));
        FreeLibrary(g_dll);
        g_dll = nullptr;
        return false;
    }
    TS2_LOG_INFO("SDL %d.%d.%d loaded from SDL3.dll", SDL_VERSIONNUM_MAJOR(v), SDL_VERSIONNUM_MINOR(v),
                 SDL_VERSIONNUM_MICRO(v));
    return true;
}

float axis(SDL_Gamepad* pad, SDL_GamepadAxis a) {
    return sdl.GetGamepadAxis(pad, a) / 32767.0f;
}

void open(Pads& pads, SDL_JoystickID id) {
    for (const Pad& p : pads)
        if (p.handle && p.id == id) return;
    const auto free = std::find_if(pads.begin(), pads.end(), [](const Pad& p) { return !p.handle; });
    if (free == pads.end()) {
        TS2_LOG_WARN("gamepad %u ignored: %d pads are already connected", static_cast<unsigned>(id), kMaxPads);
        return;
    }
    SDL_Gamepad* pad = sdl.OpenGamepad(id);
    if (!pad) {
        TS2_LOG_WARN("gamepad %u could not be opened: %s", static_cast<unsigned>(id), sdl.GetError());
        return;
    }
    *free = {id, pad};
    const char* name = sdl.GetGamepadName(pad);
    TS2_LOG_INFO("gamepad connected as pad%d: %s", static_cast<int>(free - pads.begin()) + 1,
                 name ? name : "(unnamed)");
}

void close(Pads& pads, SDL_JoystickID id) {
    auto it = std::find_if(pads.begin(), pads.end(), [id](const Pad& p) { return p.handle && p.id == id; });
    if (it == pads.end()) return;
    TS2_LOG_INFO("gamepad pad%d disconnected", static_cast<int>(it - pads.begin()) + 1);
    sdl.CloseGamepad(it->handle);
    *it = {};
}

PadState readPad(SDL_Gamepad* p) {
    PadState state;
    for (int b = 0; b < padinput::kButtons; ++b)
        if (sdl.GetGamepadButton(p, static_cast<SDL_GamepadButton>(b))) state.held |= PadInputs{1} << b;
    auto press = [&](bool on, int input) {
        if (on) state.held |= PadInputs{1} << input;
    };
    const float lt = axis(p, SDL_GAMEPAD_AXIS_LEFT_TRIGGER), rt = axis(p, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    const float lx = axis(p, SDL_GAMEPAD_AXIS_LEFTX), ly = axis(p, SDL_GAMEPAD_AXIS_LEFTY);
    const float rx = axis(p, SDL_GAMEPAD_AXIS_RIGHTX), ry = axis(p, SDL_GAMEPAD_AXIS_RIGHTY);
    press(lt > kPadThreshold, padinput::LeftTrigger);
    press(rt > kPadThreshold, padinput::RightTrigger);
    press(lx < -kPadThreshold, padinput::LeftXNeg);
    press(lx > kPadThreshold, padinput::LeftXPos);
    press(ly < -kPadThreshold, padinput::LeftYNeg);
    press(ly > kPadThreshold, padinput::LeftYPos);
    press(rx < -kPadThreshold, padinput::RightXNeg);
    press(rx > kPadThreshold, padinput::RightXPos);
    press(ry < -kPadThreshold, padinput::RightYNeg);
    press(ry > kPadThreshold, padinput::RightYPos);
    state.leftX = lx;
    state.leftY = ly;
    return state;
}

// The SDL thread: starts SDL, then refreshes the pads every kPollMs until
// shutdown. `started` is set to whether SDL started.
DWORD WINAPI run(void* parameter) {
    auto* started = static_cast<std::atomic<int>*>(parameter);
    constexpr DWORD kPollMs = 2;
    // SDL has no window of its own, so pads must work without SDL's focus.
    sdl.SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!sdl.Init(SDL_INIT_GAMEPAD)) {
        TS2_LOG_ERROR("SDL gamepad init failed: %s", sdl.GetError());
        started->store(0);
        return 0;
    }
    Pads pads{};
    int n = 0;
    if (SDL_JoystickID* ids = sdl.GetGamepads(&n)) {
        for (int i = 0; i < n; ++i) open(pads, ids[i]);
        sdl.Free(ids);
    }
    if (n == 0) TS2_LOG_INFO("no gamepads connected yet (they can be plugged in any time)");
    started->store(1);

    while (!g.stop.load()) {
        SDL_Event e;
        sdl.PumpEvents();
        while (sdl.PollEvent(&e)) {
            if (e.type == SDL_EVENT_GAMEPAD_ADDED) open(pads, e.gdevice.which);
            else if (e.type == SDL_EVENT_GAMEPAD_REMOVED) close(pads, e.gdevice.which);
        }
        sdl.UpdateGamepads();
        Snapshot snapshot;
        for (int i = 0; i < kMaxPads; ++i) {
            if (!pads[i].handle) continue;
            snapshot.connected[i] = true;
            snapshot.pads[i] = readPad(pads[i].handle);
        }
        {
            std::lock_guard guard(g.lock);
            g.shared = snapshot;
        }
        Sleep(kPollMs);
    }
    for (const Pad& p : pads)
        if (p.handle) sdl.CloseGamepad(p.handle);
    sdl.Quit();
    return 0;
}

}  // namespace

bool init() {
    if (g.ready) return true;
    if (!g_dll && !loadSdl()) return false;
    constexpr int kWaiting = -1;
    std::atomic<int> started{kWaiting};
    g.stop = false;
    g.thread = CreateThread(nullptr, 0, &run, &started, 0, nullptr);
    if (!g.thread) {
        TS2_LOG_ERROR("the gamepad thread could not be started (error %lu)", GetLastError());
        return false;
    }
    while (started.load() == kWaiting) Sleep(1);
    if (!started.load()) {
        WaitForSingleObject(g.thread, INFINITE);
        CloseHandle(g.thread);
        g.thread = nullptr;
        return false;
    }
    g.ready = true;
    return true;
}

void shutdown() {
    if (!g.ready) return;
    g.stop = true;
    WaitForSingleObject(g.thread, INFINITE);
    CloseHandle(g.thread);
    g.thread = nullptr;
    g.ready = false;
}

void update() {
    if (!g.ready) return;
    std::lock_guard guard(g.lock);
    g.front = g.shared;
}

bool connected(int index) { return index >= 0 && index < kMaxPads && g.front.connected[index]; }

bool read(int index, PadInputs& held) {
    held = 0;
    if (!connected(index)) return false;
    held = g.front.pads[index].held;
    return true;
}

bool leftStick(int index, float& x, float& y) {
    x = y = 0;
    if (!connected(index)) return false;
    x = g.front.pads[index].leftX;
    y = g.front.pads[index].leftY;
    return true;
}

}  // namespace ts2::gamepads
