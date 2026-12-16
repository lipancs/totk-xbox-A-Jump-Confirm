#include "xac/option_setting.hpp"

#include <string.h>

namespace xac {

bool ParseSwapJumpControls(const uint8_t* data, size_t size, bool* enabled) {
    if (!data || !enabled || size < kSwapJumpControlsFileOffset + 8) return false;

    uint32_t key = 0;
    uint32_t value = 0;
    memcpy(&key, data + kSwapJumpControlsFileOffset, sizeof key);
    memcpy(&value, data + kSwapJumpControlsFileOffset + 4, sizeof value);
    if (key != kSwapJumpControlsKey || value > 1) return false;
    *enabled = value != 0;
    return true;
}

}  // namespace xac
