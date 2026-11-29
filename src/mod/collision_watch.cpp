#include "mod/collision_watch.hpp"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

#include "common/log.hpp"
#include "game/addresses.hpp"
#include "game/engine.hpp"
#include "hook/hook.hpp"

namespace ts2::collisionwatch {
namespace {

using namespace game;

using VoidFn = void(__cdecl*)();

// The watched arrays.
struct Watched {
    uintptr_t at;
    int count;
    const char* name;
};
constexpr Watched kWatched[] = {
    {addr::kCollisionObjects, addr::kCollisionObjectCount, "object"},
    {addr::kCollisionInstances, addr::kCollisionInstanceCount, "instance"},
};
constexpr int kMaxLines = 20000;
constexpr uint32_t kSummaryFrames = 600;

// The fields of the watched object, one per debug register.
struct Field {
    uint32_t offset;
    bool reads;
    const char* name;
};
constexpr Field kFields[] = {
    {0x30, true, "flags"},
    {0x2C, true, "contact"},
    {0x00, false, "x"},
    {0x08, false, "z"},
};
constexpr int kMaxHits = 256;

// A game instruction that touched a watched field in a phase. `after` is the
// address of the instruction after it, where the CPU stops.
struct Hit {
    const char* phase;
    uint32_t after;
    uint8_t field;
    uint32_t count;
    uint32_t windowCount;
    bool logged;
};

hook::Hook<VoidFn> g_worldUpdate;

struct State {
    bool on = false;
    std::vector<uint8_t> snapshot[std::size(kWatched)];
    uint32_t frame = 0;
    int lines = 0;
    const char* phase = "particles, drawing and player 1";
    int watchedObject = -1;
    Hit hits[kMaxHits] = {};
    long hitCount = 0;
    long hitsDropped = 0;
};
State g;

bool logLine() {
    if (g.lines >= kMaxLines) return false;
    if (++g.lines == kMaxLines) TS2_LOG_INFO("collision watch: line limit reached");
    return true;
}

LONG CALLBACK onDebugTrap(EXCEPTION_POINTERS* info) {
    if (info->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT* context = info->ContextRecord;
    const DWORD triggered = context->Dr6 & 0xF;
    if (triggered == 0) return EXCEPTION_CONTINUE_SEARCH;
    context->Dr6 = 0;
    const uint32_t after = context->Eip;
    if (after < addr::kCodeBegin || after >= addr::kCodeEnd) return EXCEPTION_CONTINUE_EXECUTION;
    for (uint8_t field = 0; field < std::size(kFields); ++field) {
        if (!(triggered & (1u << field))) continue;
        Hit* hit = nullptr;
        const long count = g.hitCount;
        for (long i = 0; i < count; ++i) {
            Hit& h = g.hits[i];
            if (h.after == after && h.field == field && h.phase == g.phase) {
                hit = &h;
                break;
            }
        }
        if (!hit) {
            if (count >= kMaxHits) {
                ++g.hitsDropped;
                continue;
            }
            hit = &g.hits[count];
            *hit = {g.phase, after, field, 0, 0, false};
            g.hitCount = count + 1;
        }
        ++hit->count;
        ++hit->windowCount;
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

// Sets the debug registers of `thread`, which must not be the calling thread.
struct DebugRegisters {
    HANDLE thread;
    uintptr_t at[4];
    uint32_t control;
    bool ok;
};

DWORD WINAPI setDebugRegisters(void* parameter) {
    auto* request = static_cast<DebugRegisters*>(parameter);
    if (SuspendThread(request->thread) == static_cast<DWORD>(-1)) return 0;
    CONTEXT context = {};
    context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    if (GetThreadContext(request->thread, &context)) {
        context.Dr0 = request->at[0];
        context.Dr1 = request->at[1];
        context.Dr2 = request->at[2];
        context.Dr3 = request->at[3];
        context.Dr6 = 0;
        context.Dr7 = request->control;
        request->ok = SetThreadContext(request->thread, &context) != 0;
    }
    ResumeThread(request->thread);
    return 0;
}

// Watches movable object `index` on the calling thread, the game's.
void watchObject(int index) {
    g.watchedObject = index;
    static bool handlerAdded = false;
    if (!handlerAdded) {
        if (!AddVectoredExceptionHandler(1, &onDebugTrap)) {
            TS2_LOG_ERROR("collision watch: AddVectoredExceptionHandler failed");
            return;
        }
        handlerAdded = true;
    }
    DebugRegisters request = {};
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &request.thread,
                         THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT, FALSE, 0)) {
        TS2_LOG_ERROR("collision watch: DuplicateHandle failed (%lu)", GetLastError());
        return;
    }
    const uintptr_t object = addr::kCollisionObjects + index * addr::kCollisionEntrySize;
    constexpr uint32_t kWrite = 1, kReadWrite = 3, kFourBytes = 3;
    for (int i = 0; i < 4; ++i) {
        request.at[i] = object + kFields[i].offset;
        const uint32_t type = kFields[i].reads ? kReadWrite : kWrite;
        request.control |= (1u << (2 * i)) | (type << (16 + 4 * i)) | (kFourBytes << (18 + 4 * i));
    }
    HANDLE helper = CreateThread(nullptr, 0, &setDebugRegisters, &request, 0, nullptr);
    if (helper) {
        WaitForSingleObject(helper, INFINITE);
        CloseHandle(helper);
    }
    CloseHandle(request.thread);
    if (request.ok)
        TS2_LOG_INFO("collision watch %u: watching object %d (0x%08X) with the debug registers", g.frame, index,
                     static_cast<unsigned>(object));
    else
        TS2_LOG_ERROR("collision watch: setting the debug registers failed");
}

void compare(const char* phase) {
    for (size_t w = 0; w < std::size(kWatched); ++w) {
        const Watched& watched = kWatched[w];
        const auto* now = reinterpret_cast<const uint32_t*>(watched.at);
        auto* was = reinterpret_cast<uint32_t*>(g.snapshot[w].data());
        const size_t dwords = watched.count * addr::kCollisionEntrySize / sizeof(uint32_t);
        for (size_t i = 0; i < dwords; ++i) {
            if (now[i] == was[i]) continue;
            const size_t offset = i * sizeof(uint32_t);
            const int entry = static_cast<int>(offset / addr::kCollisionEntrySize);
            const uint32_t field = static_cast<uint32_t>(offset % addr::kCollisionEntrySize);
            if (logLine())
                TS2_LOG_INFO("collision watch %u %s: %s %d +0x%02X 0x%08X -> 0x%08X", g.frame, phase, watched.name,
                             entry, field, was[i], now[i]);
            was[i] = now[i];
            if (w == 0 && field == 0x30 && g.frame > 1 && g.watchedObject < 0) watchObject(entry);
        }
    }
}

void logHits() {
    const long count = g.hitCount;
    for (long i = 0; i < count; ++i) {
        Hit& hit = g.hits[i];
        if (hit.logged || !logLine()) continue;
        hit.logged = true;
        TS2_LOG_INFO("collision watch %u %s: %s %s by the instruction before 0x%08X", g.frame, hit.phase,
                     kFields[hit.field].reads ? "access to" : "write to", kFields[hit.field].name, hit.after);
    }
    if (g.frame % kSummaryFrames != 0 || count == 0) return;
    for (long i = 0; i < count; ++i) {
        Hit& hit = g.hits[i];
        if (hit.windowCount == 0 || !logLine()) continue;
        TS2_LOG_INFO("collision watch %u counts: %s, %s, before 0x%08X: %u in the last %u frames", g.frame, hit.phase,
                     kFields[hit.field].name, hit.after, hit.windowCount, kSummaryFrames);
        hit.windowCount = 0;
    }
    if (g.hitsDropped && logLine()) TS2_LOG_INFO("collision watch: %ld hits not recorded (table full)", g.hitsDropped);
}

void __cdecl worldUpdate() {
    ++g.frame;
    enter("world");
    g_worldUpdate.original();
    enter("player 1 after the world");
}

}  // namespace

bool install() {
    for (size_t w = 0; w < std::size(kWatched); ++w) {
        const Watched& watched = kWatched[w];
        g.snapshot[w].resize(watched.count * addr::kCollisionEntrySize);
        std::memcpy(g.snapshot[w].data(), reinterpret_cast<const void*>(watched.at), g.snapshot[w].size());
    }
    g.on = true;
    TS2_LOG_WARN("collision watch on");
    return g_worldUpdate.install(addr::fn::WorldUpdate, &worldUpdate, "WorldUpdate");
}

void enter(const char* phase) {
    if (!g.on) return;
    compare(g.phase);
    logHits();
    g.phase = phase;
}

}  // namespace ts2::collisionwatch
