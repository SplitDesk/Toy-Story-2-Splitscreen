#include "mod/input.hpp"

#include <array>
#include <cstdio>

#include "common/log.hpp"
#include "core/join_slots.hpp"
#include "core/pad_mapping.hpp"
#include "game/addresses.hpp"
#include "game/engine.hpp"
#include "hook/hook.hpp"
#include "input/gamepads.hpp"

namespace ts2::input {
namespace {

using namespace game;

// Devices are numbered: the gamepads first, then the keyboard.
constexpr int kMaxPads = gamepads::kMaxPads;
constexpr int kKeyboard = kMaxPads;
constexpr int kDevices = kMaxPads + 1;

using PollInputFn = void(__cdecl*)();
using MainMenuFn = int(__cdecl*)();

hook::Hook<PollInputFn> g_pollInput;
hook::Hook<MainMenuFn> g_mainMenu;

struct State {
    PadLayout layout = PadLayout::defaults();
    JoinSlots slots;
    bool sdlTried = false, sdlReady = false;
    // Each device's buttons at the last poll, and the device that pressed
    // Jump last while nobody had joined.
    std::array<uint16_t, kDevices> held{};
    int lastJump = JoinSlots::kNoDevice;
    // Whether each pad number was connected at the last poll.
    std::array<bool, kMaxPads> connected{};
    std::array<PadState, kMaxPlayers> slotStates{};
};
State g;

const char* deviceName(int device, char* buffer, size_t size) {
    if (device == kKeyboard) return "the keyboard";
    std::snprintf(buffer, size, "pad%d", device + 1);
    return buffer;
}

// Returns the first player whose pad is no longer connected, or -1.
int padlessSlot() {
    for (int slot = 0; slot < g.slots.players(); ++slot) {
        const int device = g.slots.deviceOf(slot);
        if (device < kMaxPads && !g.connected[device]) return slot;
    }
    return -1;
}

// Gives `device`, which nobody uses, to the first player whose pad is gone;
// returns whether there was one.
bool takeOver(int device) {
    const int slot = padlessSlot();
    if (slot < 0 || !g.slots.assign(slot, device)) return false;
    char name[16];
    TS2_LOG_INFO("player %d continues on %s", slot + 1, deviceName(device, name, sizeof name));
    return true;
}

// A device nobody uses joins: as the first player whose pad is gone, or as
// a new player.
void join(int device) {
    if (g.slots.players() > 0 && takeOver(device)) return;
    const int slot = g.slots.join(device);
    if (slot < 0) return;
    char name[16];
    TS2_LOG_INFO("player %d joined on %s", slot + 1, deviceName(device, name, sizeof name));
}

// Reads one gamepad into the game's controller state.
PadState readPad(int pad) {
    PadInputs inputs = 0;
    float x = 0, y = 0;
    if (!gamepads::read(pad, inputs) || !gamepads::leftStick(pad, x, y)) return {};
    return padStateFrom(padToGameBits(inputs, g.layout), x, y);
}

// The game's poll with its DirectInput joystick off leaves the keyboard's
// state in the game's variables. The stick is only valid while a direction is
// held.
PadState readKeyboard() {
    PadState state;
    state.buttons = mem<uint16_t>(addr::kPolledButtons);
    if (hasInput(state.buttons, gameinput::kDirections)) {
        state.stickX = mem<int32_t>(addr::kStickX);
        state.stickY = mem<int32_t>(addr::kStickY);
    }
    return state;
}

// Gives the game one controller state.
void writeGameState(const PadState& state, bool analogue) {
    mem<uint16_t>(addr::kPolledButtons) = state.buttons;
    mem<int32_t>(addr::kStickX) = state.stickX;
    mem<int32_t>(addr::kStickY) = state.stickY;
    if (analogue) mem<int32_t>(addr::kAnalogMode) = 1;
}

// Replaces the game's input poll: reads every device, lets new players join
// and hands the game player 1's state, or every device's while nobody has
// joined. A player whose pad is disconnected keeps his slot, with nothing
// held; the next pad connected, or a press of Jump or Menu on a device
// nobody uses, takes it over.
void __cdecl pollInput() {
    mem<int32_t>(addr::kJoystickActive) = 0;
    g_pollInput.original();

    if (!g.sdlTried) {
        g.sdlTried = true;
        g.sdlReady = gamepads::init();
    }
    if (g.sdlReady) gamepads::update();

    std::array<PadState, kDevices> now{};
    std::array<bool, kMaxPads> connected{};
    for (int pad = 0; pad < kMaxPads; ++pad) {
        connected[pad] = g.sdlReady && gamepads::connected(pad);
        if (connected[pad]) now[pad] = readPad(pad);
    }
    now[kKeyboard] = readKeyboard();
    const std::array<bool, kMaxPads> before = g.connected;
    g.connected = connected;
    if (g.slots.players() > 0)
        for (int pad = 0; pad < kMaxPads; ++pad)
            if (connected[pad] && !before[pad] && g.slots.slotOf(pad) < 0) takeOver(pad);

    constexpr uint16_t kJoinButtons = gameinput::kJump | gameinput::kMenu;
    const bool nobody = g.slots.players() == 0;
    for (int device = 0; device < kDevices; ++device) {
        const uint16_t pressed = now[device].buttons & ~g.held[device];
        g.held[device] = now[device].buttons;
        if (nobody) {
            if (hasInput(pressed, gameinput::kJump)) g.lastJump = device;
        } else if (hasInput(pressed, kJoinButtons) && g.slots.slotOf(device) < 0) {
            join(device);
        }
    }

    g.slotStates.fill({});
    if (nobody) {
        PadState all;
        for (const PadState& s : now) {
            all.buttons |= s.buttons;
            if (!all.stickX) all.stickX = s.stickX;
            if (!all.stickY) all.stickY = s.stickY;
        }
        writeGameState(all, false);
        return;
    }
    for (int slot = 0; slot < g.slots.players(); ++slot) g.slotStates[slot] = now[g.slots.deviceOf(slot)];
    const int first = g.slots.deviceOf(0);
    writeGameState(now[first], first != kKeyboard);
}

// The main menu follows the title screen: the device that skipped it becomes
// player 1. A return of 1 goes back to the title screen.
int __cdecl mainMenu() {
    constexpr int kBackToTitle = 1;
    if (g.slots.players() == 0) join(g.lastJump != JoinSlots::kNoDevice ? g.lastJump : kKeyboard);
    const int result = g_mainMenu.original();
    if (result == kBackToTitle) {
        g.slots.reset(kMaxPlayers);
        g.lastJump = JoinSlots::kNoDevice;
        TS2_LOG_INFO("title screen: all players left");
    }
    return result;
}

}  // namespace

bool install(const Config& cfg) {
    g.layout = cfg.padLayout;
    g.slots.reset(kMaxPlayers);
    return g_pollInput.install(addr::fn::PollInput, &pollInput, "PollInput") &&
           g_mainMenu.install(addr::fn::MainMenu, &mainMenu, "MainMenu");
}

int players() { return g.slots.players(); }

PadState state(int slot) { return slot >= 0 && slot < kMaxPlayers ? g.slotStates[slot] : PadState{}; }

uint16_t buttons(int slot) { return state(slot).buttons; }

void leave(int slot) {
    if (g.slots.leave(slot)) TS2_LOG_INFO("player %d left", slot + 1);
}

}  // namespace ts2::input
