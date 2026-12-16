#pragma once

#include <stdint.h>

namespace xac {

// Finds the JUMP_SLOT relocation of `symbol` in the loaded NSO image of the game's main module and returns
// the address of its GOT slot. `base` is the guest address of main and `size` the mapped image size.
bool FindJumpSlot(uintptr_t base, uint64_t size, const char* symbol, uintptr_t* slot);

// Writes an eight-byte pointer into a GOT slot. The address must be 8-byte aligned.
bool PatchPointer(uintptr_t address, uintptr_t value);

}  // namespace xac
