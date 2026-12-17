#pragma once

#include <stddef.h>
#include <stdint.h>

namespace xac {

// Reads the game's own eui screen state (TotK 1.4.3) and answers whether the current context is an in-game menu.
//
// The object is deliberately plain data: initialize it once, then call IsMenu() from the game thread, once per
// controller poll. It reads only the loaded main image and the objects reachable from its screen manager; it calls
// no game code. It is also compiled for the host tests with a synthetic image.
class UiContext {
public:
    void Initialize(uintptr_t main_base, uintptr_t main_size, uintptr_t screen_manager_slot_offset);
    bool IsMenu();
    // True when the menu just reported by IsMenu() is the L ability menu (ShortCutMainItem_00), for context logging.
    // Call IsMenu() first.
    bool IsAbilityMenu() const;

    // Clears the cached menu screen. Tests use it between scenarios too.
    void ResetCache();

private:
    struct ScanResult {
        bool explicit_non_gameplay;
        bool cache_still_open;
        bool ability_menu;
    };

    bool IsMainPointer(uintptr_t address, uint64_t length) const;
    bool IsGameObject(uintptr_t address) const;
    uintptr_t ScreenManager() const;
    uintptr_t FocusScreen() const;
    bool ReadLayoutName(uintptr_t screen, char* out, size_t capacity) const;
    bool ReadOpenScreenName(uintptr_t screen, char* out, size_t capacity) const;
    ScanResult ScanScreens() const;

    uintptr_t main_base_;
    uintptr_t main_size_;
    uintptr_t screen_manager_slot_;
    uintptr_t cached_screen_;
    char cached_name_[48];
    bool initialized_;
    bool has_cache_;
    bool ability_menu_;
};

// TotK 1.4.3: eui::ScreenMgr::sInstance, a pointer in main's data.
constexpr uintptr_t kScreenManagerSlot143 = 0x3acf960ull;

}  // namespace xac
