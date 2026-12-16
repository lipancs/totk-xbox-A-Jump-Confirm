#pragma once

#include <stddef.h>
#include <stdint.h>

namespace xac {

// Tears of the Kingdom 1.4.3's save:/option.sav keeps the "Swap Jump Controls" value as a 32-bit key/value pair.
// The key below is the option's identifier in that file; the value is 0 (jump on Switch X) or 1 (jump on Switch B).
constexpr uint32_t kSwapJumpControlsKey = 0xef35e764u;
constexpr size_t kSwapJumpControlsFileOffset = 0x30;

// Parses the beginning of option.sav. Returns false when the buffer is too short, the key is not the expected one,
// or the value is not a boolean. No game code and no file I/O is involved, so this is host-testable.
bool ParseSwapJumpControls(const uint8_t* data, size_t size, bool* enabled);

}  // namespace xac
