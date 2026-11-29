#include "hook/hook.hpp"

#include <windows.h>

#include <detours.h>

#include <cstdio>
#include <cstring>
#include <vector>

#include "common/log.hpp"

namespace ts2::hook {
namespace {

struct Record {
    void** original;
    void* detour;
    const char* name;
    uintptr_t target;
};

std::vector<Record> g_records;
bool g_attached = false;

}  // namespace

bool codeMatches(const Code& code, const char* name) {
    const auto* at = reinterpret_cast<const uint8_t*>(code.at);
    if (std::memcmp(at, code.bytes, code.size) == 0) return true;
    char expected[3 * Code::kMaxSize + 1] = "", found[3 * Code::kMaxSize + 1] = "";
    for (size_t i = 0; i < code.size; ++i) {
        std::snprintf(expected + 3 * i, 4, "%02X ", code.bytes[i]);
        std::snprintf(found + 3 * i, 4, "%02X ", at[i]);
    }
    TS2_LOG_ERROR("%s @ 0x%08X: unexpected code: expected %sfound %s", name, static_cast<unsigned>(code.at), expected,
                  found);
    return false;
}

bool create(const Code& code, void* detour, void** original, const char* name) {
    const uintptr_t target = code.at;
    if (g_attached) {
        TS2_LOG_ERROR("hook %s @ 0x%08X: hooks are already attached", name, static_cast<unsigned>(target));
        return false;
    }
    if (!codeMatches(code, name)) return false;
    *original = reinterpret_cast<void*>(target);
    g_records.push_back({original, detour, name, target});
    TS2_LOG_DEBUG("hook %s @ 0x%08X recorded", name, static_cast<unsigned>(target));
    return true;
}

bool enableAll() {
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    for (const Record& r : g_records) {
        const LONG error = DetourAttach(r.original, r.detour);
        if (error != NO_ERROR) {
            TS2_LOG_ERROR("hook %s @ 0x%08X failed (error %ld)", r.name, static_cast<unsigned>(r.target), error);
            DetourTransactionAbort();
            return false;
        }
    }
    const LONG error = DetourTransactionCommit();
    if (error != NO_ERROR) {
        TS2_LOG_ERROR("attaching hooks failed (error %ld)", error);
        return false;
    }
    g_attached = true;
    TS2_LOG_INFO("%u hooks attached", static_cast<unsigned>(g_records.size()));
    return true;
}

bool matches(std::span<const Patch32> patches, const char* what) {
    for (const Patch32& p : patches)
        if (*reinterpret_cast<const uint32_t*>(p.at) != p.game) {
            TS2_LOG_ERROR("%s: unexpected code at 0x%08X", what, static_cast<unsigned>(p.at));
            return false;
        }
    return true;
}

bool apply(std::span<const Patch32> patches) {
    for (const Patch32& p : patches) {
        auto* value = reinterpret_cast<uint32_t*>(p.at);
        DWORD old = 0;
        if (!VirtualProtect(value, sizeof *value, PAGE_EXECUTE_READWRITE, &old)) return false;
        *value = p.ours;
        VirtualProtect(value, sizeof *value, old, &old);
        FlushInstructionCache(GetCurrentProcess(), value, sizeof *value);
    }
    return true;
}

bool redirectCall(uintptr_t at, void* detour, uintptr_t* previous, const char* name) {
    constexpr uint8_t kCallRel32 = 0xE8;
    auto* code = reinterpret_cast<uint8_t*>(at);
    if (*code != kCallRel32) {
        TS2_LOG_ERROR("call %s @ 0x%08X: unexpected code 0x%02X", name, static_cast<unsigned>(at), *code);
        return false;
    }
    const uintptr_t next = at + 5;
    auto* rel = reinterpret_cast<int32_t*>(code + 1);
    *previous = next + *rel;
    DWORD old = 0;
    if (!VirtualProtect(rel, sizeof *rel, PAGE_EXECUTE_READWRITE, &old)) return false;
    *rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(detour) - next);
    VirtualProtect(rel, sizeof *rel, old, &old);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    TS2_LOG_INFO("call %s @ 0x%08X redirected (it called 0x%08X)", name, static_cast<unsigned>(at),
                 static_cast<unsigned>(*previous));
    return true;
}

bool installInline(const Code& replaced, InlineHandler handler, const char* name) {
    constexpr size_t kCallSize = 5, kStubExtra = 4 + 6 + 6 + 16, kStubArea = 0x1000;
    static uint8_t* area = nullptr;
    static size_t used = 0;

    const uintptr_t at = replaced.at;
    const std::span<const uint8_t> expected = replaced.expected();
    auto* code = reinterpret_cast<uint8_t*>(at);
    if (expected.size() < kCallSize || !codeMatches(replaced, name)) return false;
    if (!area) {
        constexpr DWORD kAllocate = MEM_RESERVE | MEM_COMMIT;
        area = static_cast<uint8_t*>(VirtualAlloc(nullptr, kStubArea, kAllocate, PAGE_EXECUTE_READWRITE));
    }
    if (!area || used + expected.size() + kStubExtra > kStubArea) return false;

    // The stub: the return address is put aside in a slot before the stub so
    // the replaced code sees the game's stack (it may push or address esp);
    // pop [slot], the replaced code, push [slot], then pushfd, pushad, push
    // esp, call handler, add esp 4, popad, popfd, ret.
    const auto slot = reinterpret_cast<uint32_t>(area + used);
    used += sizeof(uint32_t);
    uint8_t* stub = area + used;
    uint8_t* p = stub;
    *p++ = 0x8F;
    *p++ = 0x05;
    std::memcpy(p, &slot, sizeof slot);
    p += sizeof slot;
    std::memcpy(p, expected.data(), expected.size());
    p += expected.size();
    *p++ = 0xFF;
    *p++ = 0x35;
    std::memcpy(p, &slot, sizeof slot);
    p += sizeof slot;
    *p++ = 0x9C;
    *p++ = 0x60;
    *p++ = 0x54;
    *p++ = 0xE8;
    const int32_t toHandler =
        static_cast<int32_t>(reinterpret_cast<uintptr_t>(handler) - reinterpret_cast<uintptr_t>(p + 4));
    std::memcpy(p, &toHandler, sizeof toHandler);
    p += sizeof toHandler;
    *p++ = 0x83;
    *p++ = 0xC4;
    *p++ = 0x04;
    *p++ = 0x61;
    *p++ = 0x9D;
    *p++ = 0xC3;
    used = static_cast<size_t>(p - area);

    DWORD old = 0;
    if (!VirtualProtect(code, expected.size(), PAGE_EXECUTE_READWRITE, &old)) return false;
    const int32_t toStub = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (at + kCallSize));
    code[0] = 0xE8;
    std::memcpy(code + 1, &toStub, sizeof toStub);
    std::memset(code + kCallSize, 0x90, expected.size() - kCallSize);
    VirtualProtect(code, expected.size(), old, &old);
    FlushInstructionCache(GetCurrentProcess(), code, expected.size());
    TS2_LOG_DEBUG("inline hook %s @ 0x%08X installed", name, static_cast<unsigned>(at));
    return true;
}

void shutdown() {
    if (!g_attached) return;
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    for (const Record& r : g_records) DetourDetach(r.original, r.detour);
    DetourTransactionCommit();
    g_attached = false;
}

}  // namespace ts2::hook
