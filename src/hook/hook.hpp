#pragma once
// Function hooks built on Microsoft Detours.
//
// A Hook redirects one game function to a replacement in the mod. Hooks are
// recorded by install() and attached together by enableAll(); until then,
// original() calls the game function itself. Every hook is given the code it
// expects at its address and is not made when the code differs.

#include <cstddef>
#include <cstdint>
#include <span>

// The return address of the current function. Inside a replacement it is the
// address in the game code that called the hooked function.
#if defined(_MSC_VER)
#include <intrin.h>
#define TS2_RETURN_ADDRESS() reinterpret_cast<uintptr_t>(_ReturnAddress())
#else
#define TS2_RETURN_ADDRESS() reinterpret_cast<uintptr_t>(__builtin_return_address(0))
#endif

namespace ts2::hook {

// A place in the game's code and the instructions expected there.
struct Code {
    static constexpr size_t kMaxSize = 12;
    uintptr_t at;
    size_t size;
    uint8_t bytes[kMaxSize];

    std::span<const uint8_t> expected() const { return {bytes, size}; }
};

// Returns whether the game's code at `code.at` is `code`'s; logs the
// difference when it is not.
bool codeMatches(const Code& code, const char* name);

// Records a hook from `code` to `detour` when the code is as expected.
// `original` holds the target until the hooks are attached, and the
// trampoline to the original code after.
bool create(const Code& code, void* detour, void** original, const char* name);

// Attaches every recorded hook in one transaction.
bool enableAll();

// Detaches every attached hook.
void shutdown();

// A 32-bit value in the game's code: its address, the game's value and the
// mod's.
struct Patch32 {
    uintptr_t at;
    uint32_t game, ours;
};

// Returns whether every patch's address holds the game's value; logs the
// first that does not.
bool matches(std::span<const Patch32> patches, const char* what);

// Writes the mod's values; returns false when the code cannot be written.
bool apply(std::span<const Patch32> patches);

// Points the `call rel32` instruction at `at` to `detour` and stores the
// address it called before in `previous`, which may be another mod's
// function. Returns false, changing nothing, when `at` is not such a call.
bool redirectCall(uintptr_t at, void* detour, uintptr_t* previous, const char* name);

// The registers at an inline hook, in the order pushad stores them. A handler
// may change them.
struct Registers {
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
};
using InlineHandler = void(__cdecl*)(Registers* registers);

// Hooks the middle of a function. `code` is whole instructions, five bytes or
// more, that do not depend on where they run; they may use the stack. They are replaced by a call to
// a stub that runs them and then `handler`, keeping the registers and flags.
// Returns false, changing nothing, when the game's code is not `code`'s. The
// hook is in place at once.
bool installInline(const Code& code, InlineHandler handler, const char* name);

// One hooked game function of type Fn.
template <typename Fn>
class Hook {
public:
    bool install(const Code& code, Fn detour, const char* name) {
        name_ = name;
        return create(code, reinterpret_cast<void*>(detour), reinterpret_cast<void**>(&original_), name);
    }
    template <typename... Args>
    auto original(Args... args) const { return original_(args...); }
    Fn trampoline() const { return original_; }
    const char* name() const { return name_; }

private:
    Fn original_ = nullptr;
    const char* name_ = "";
};

}  // namespace ts2::hook
