#pragma once

#include <stdint.h>

namespace xac {

// Installs the GOT redirects in the game's main module. Returns true when at least one GetNpadStates stream is hooked.
// Safe to call only from the plugin's init, after TOTKRecomp loaded main.
bool InstallNpadHooks(uintptr_t main_base, uintptr_t main_size);

}  // namespace xac
