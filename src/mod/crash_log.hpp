#pragma once
// Writes a crash report to the log when the game crashes in the exe or in the
// mod: the address, the memory it accessed, the registers and the return
// addresses on the stack. One report per run.

#include <windows.h>

namespace ts2::crashlog {

// Adds the exception handler; `self` is the mod's module.
void install(HMODULE self);

}  // namespace ts2::crashlog
