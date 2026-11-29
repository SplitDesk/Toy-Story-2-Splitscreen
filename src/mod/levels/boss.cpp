// What the boss levels share: their scenes for every player.

#include "mod/levels/boss.hpp"

#include <cstdint>
#include <cstring>

#include "mod/players/shared.hpp"

namespace ts2::levels::boss {
namespace {

using game::mem;
using game::Player;
namespace addr = game::addr;
using players::g;

using CameraToFn = void(__cdecl*)(const void* object, int time, int a3);
CameraToFn g_cameraTo = nullptr;

using CameraPathFn = void(__cdecl*)(const int32_t* lookAt, const int32_t* place);
CameraPathFn g_cameraPath = nullptr;

void __cdecl scenePathCall(const int32_t* lookAt, const int32_t* place) {
    g_cameraPath(lookAt, place);
    shareSceneCamera();
    const int from = g.current;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == from || !inScene(slot)) continue;
        players::switchTo(slot);
        g_cameraPath(lookAt, place);
    }
    players::switchTo(from);
}

// The int32 x, y, z of a scene camera point.
constexpr size_t kPointSize = 12;

// The talk a fight waits for: its talker and his talk timer.
using StartTalkFn = void(__cdecl*)(int creature, int path, int, int, int, int);
StartTalkFn g_startTalk = nullptr;
int g_talker = -1;
int32_t g_talkTimer = 0;

void __cdecl talkWaitStart(hook::Registers*) {
    const int slot = players::has(g_talker) ? g_talker : g.current;
    g_talkTimer = players::varOf<int32_t>(slot, addr::kTalkTimer);
}

void __cdecl talkWaitTalk(int creature, int path, int a3, int a4, int a5, int a6) {
    g_startTalk(creature, path, a3, a4, a5, a6);
    g_talker = g.current;
    g_talkTimer = mem<int32_t>(addr::kTalkTimer);
}

}  // namespace

bool inScene(int slot) { return players::has(slot) && !g.watching[slot]; }

bool redirectCameraCall(const hook::Code& call, uintptr_t callAt, void* handler, const char* name) {
    uintptr_t previous = 0;
    if (!hook::codeMatches(call, name) || !hook::redirectCall(callAt, handler, &previous, name)) return false;
    g_cameraTo = reinterpret_cast<CameraToFn>(previous);
    return true;
}

void cameraToAll(const void* object, int time, int a3, int32_t shift) {
    g_cameraTo(object, time, a3);
    const int from = g.current;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == from || !inScene(slot)) continue;
        players::switchTo(slot);
        Player& player = mem<Player>(addr::kPlayer);
        player.x += shift;
        player.z += shift;
        g_cameraTo(object, time, a3);
        player.x -= shift;
        player.z -= shift;
    }
    players::switchTo(from);
}

void __cdecl cameraCall(const void* object, int time, int a3) { cameraToAll(object, time, a3, 0); }

void shareSceneCamera() {
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !inScene(slot)) continue;
        std::memcpy(&players::varOf<uint8_t>(slot, addr::kCameraLookAt), &mem<uint8_t>(addr::kCameraLookAt),
                    kPointSize);
        std::memcpy(&players::varOf<uint8_t>(slot, addr::kCameraPlace), &mem<uint8_t>(addr::kCameraPlace),
                    kPointSize);
    }
}

bool redirectScenePathCall(const hook::Code& call, uintptr_t callAt, const char* name) {
    uintptr_t previous = 0;
    if (!hook::codeMatches(call, name) ||
        !hook::redirectCall(callAt, reinterpret_cast<void*>(&scenePathCall), &previous, name))
        return false;
    g_cameraPath = reinterpret_cast<CameraPathFn>(previous);
    return true;
}

void startLevelEnds() {
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (slot == g.current || !inScene(slot)) continue;
        int32_t& state = players::varOf<int32_t>(slot, addr::kEventState);
        if (state == 0) state = 1;
    }
}

bool isUpdate(const uint8_t* creature, uintptr_t update) {
    return *reinterpret_cast<const uint32_t*>(creature + addr::kCreatureCallback) == update;
}

int32_t playerY(int slot) { return players::varOf<Player>(slot, addr::kPlayer).y; }

int32_t cameraArea(int slot) { return g.areaKnown[slot] ? g.area[slot] : mem<int32_t>(addr::kCameraArea); }

int nearestInScene(int32_t x, int32_t z) {
    int nearest = g.current;
    int64_t best = INT64_MAX;
    for (int slot = 0; slot < kMaxPlayers; ++slot) {
        if (!inScene(slot)) continue;
        const Player& p = players::varOf<Player>(slot, addr::kPlayer);
        const int64_t dx = static_cast<int64_t>(p.x) - x, dz = static_cast<int64_t>(p.z) - z;
        const int64_t d = dx * dx + dz * dz;
        if (d < best || (d == best && slot == g.current)) {
            best = d;
            nearest = slot;
        }
    }
    return nearest;
}

bool installTalkWait(const TalkWait& wait, const char* name) {
    const auto ours = reinterpret_cast<uint32_t>(&g_talkTimer);
    const hook::Patch32 patches[] = {{wait.timerRead, static_cast<uint32_t>(addr::kTalkTimer), ours}};
    uintptr_t previous = 0;
    if (!hook::codeMatches(wait.talkCall, name) || !hook::matches(patches, name) ||
        !hook::installInline(wait.start, &talkWaitStart, name) ||
        !hook::redirectCall(wait.talkCallAt, reinterpret_cast<void*>(&talkWaitTalk), &previous, name))
        return false;
    g_startTalk = reinterpret_cast<StartTalkFn>(previous);
    return hook::apply(patches);
}

}  // namespace ts2::levels::boss
