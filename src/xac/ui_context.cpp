#include "xac/ui_context.hpp"

namespace xac {
namespace {

// TotK 1.4.3 eui layouts, from TOTKRecomp's runtime/menu_cursor.c. They are read-only observations of the game's
// own objects; no game code is called.
constexpr uint64_t kScreenManagerBoxManager = 0x3f8;
constexpr uint64_t kBoxManagerControls = 0x28;
constexpr uint64_t kControlActiveNode = 0x58;
constexpr uint64_t kNodeScreen = 0x20;
constexpr uint64_t kScreenLayout = 0x28;
constexpr uint64_t kScreenState = 0x16e;
constexpr uint8_t kScreenOpened = 2;
constexpr uint64_t kLayoutName = 0x30;
constexpr uint64_t kScreenManagerCount = 0x8;
constexpr uint64_t kScreenManagerScreens = 0x10;

constexpr int32_t kMaxScreens = 1024;
constexpr size_t kNameCapacity = 48;

inline uint8_t Read8(uintptr_t address) {
    return *reinterpret_cast<const volatile uint8_t*>(address);
}

inline uint32_t Read32(uintptr_t address) {
    uint32_t value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address), sizeof value);
    return value;
}

inline uint64_t Read64(uintptr_t address) {
    uint64_t value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address), sizeof value);
    return value;
}

inline bool LooksLikePointer(uintptr_t value) {
    return value >= 0x10000ull && value < (1ull << 47);
}

inline bool LooksLikeObject(uintptr_t value) {
    return LooksLikePointer(value) && (value & 7u) == 0;
}

inline bool StringEquals(const char* a, const char* b) {
    while (true) {
        if (*a != *b) return false;
        if (*a == '\0') return true;
        ++a;
        ++b;
    }
}

// The D-pad quick-select strips, Autobuild's list and the Purah Pad camera keep gameplay semantics. The L ability
// wheel (ShortCutMainItem_00) is deliberately not here: it is handled as a menu like the ordinary menus, see below.
inline bool IsGameplayFocusName(const char* name) {
    return StringEquals(name, "ShortCut_00") || StringEquals(name, "AutoBuilder_00") ||
           StringEquals(name, "CameraPointer_00");
}

// Screens whose open state means the player is not in ordinary gameplay even when they have no focus box. Different
// from the TOTKRecomp menu cursor, the fades are included: while a fade is on screen, a held A must not turn into a
// jump on the frame the fade ends. Pouch_00 is the pause/inventory root, SystemLoadList_00/SystemSaveLoad_00 are its
// save list and confirmation, Title_00 is the title menu, and ShortCutMainItem_00 is the L ability wheel, which on
// game 1.4.3 opens without a focus box. None of them appears during ordinary gameplay.
inline bool IsKnownMenuOrTransitionName(const char* name) {
    return StringEquals(name, "MessageDialog_00") || StringEquals(name, "Title_00") ||
           StringEquals(name, "Pouch_00") || StringEquals(name, "SystemLoadList_00") ||
           StringEquals(name, "SystemSaveLoad_00") || StringEquals(name, "LoadingFade_00") ||
           StringEquals(name, "EventFade_00") || StringEquals(name, "ShortCutMainItem_00");
}

inline void CopyString(char* out, size_t capacity, const char* value) {
    if (!out || capacity == 0) return;
    size_t i = 0;
    while (i + 1 < capacity && value[i] != '\0') {
        out[i] = value[i];
        ++i;
    }
    out[i] = '\0';
}

}  // namespace

void UiContext::Initialize(uintptr_t main_base, uintptr_t main_size, uintptr_t screen_manager_slot_offset) {
    main_base_ = main_base;
    main_size_ = main_size;
    screen_manager_slot_ = screen_manager_slot_offset;
    initialized_ = main_base != 0 && main_size != 0;
    has_cache_ = false;
    ability_menu_ = false;
    cached_screen_ = 0;
    cached_name_[0] = '\0';
}

void UiContext::ResetCache() {
    has_cache_ = false;
    cached_screen_ = 0;
    cached_name_[0] = '\0';
}

bool UiContext::IsMenu() {
    ability_menu_ = false;
    if (!initialized_) return false;

    // A focus box on a gameplay overlay (quick-select strip, Autobuild list, Purah Pad camera) is not a menu, even
    // though it is a focus state. It takes priority over the cache so that opening one never inherits menu semantics
    // from a previous screen. The L ability wheel is menu-like, so it does not take this early exit.
    const uintptr_t focus = FocusScreen();
    char focus_name[kNameCapacity];
    focus_name[0] = '\0';
    if (focus) ReadLayoutName(focus, focus_name, sizeof focus_name);
    if (focus && IsGameplayFocusName(focus_name)) {
        ResetCache();
        return false;
    }

    const ScanResult scan = ScanScreens();
    if (scan.ability_menu) ability_menu_ = true;

    // The title, pause menu root and its load/save screens, dialogue windows, the Purah Pad frame/background, the
    // loading/event fades and the L ability wheel (ShortCutMainItem_00) are not ordinary gameplay.
    // AppMenuOverlay_00 plus AppMenuBG_00 is the Purah Pad menu (inventory, map, System); the Scope opens
    // AppMenuOverlay_00 without AppMenuBG_00 and stays gameplay.
    if (scan.explicit_non_gameplay) return true;

    if (focus) {
        if (StringEquals(focus_name, "ShortCutMainItem_00")) ability_menu_ = true;
        cached_screen_ = focus;
        has_cache_ = true;
        CopyString(cached_name_, sizeof cached_name_, focus_name);
        return true;
    }

    if (has_cache_ && scan.cache_still_open) return true;

    ResetCache();
    return false;
}

bool UiContext::IsAbilityMenu() const { return ability_menu_; }

bool UiContext::IsMainPointer(uintptr_t address, uint64_t length) const {
    if (address < main_base_) return false;
    const uint64_t offset = static_cast<uint64_t>(address - main_base_);
    return offset <= main_size_ && length <= main_size_ - offset;
}

bool UiContext::IsGameObject(uintptr_t address) const {
    if (!LooksLikeObject(address)) return false;
    // The object lives on the heap; what has to lie in main is its vtable.
    const uint64_t vtable = Read64(address);
    return IsMainPointer(vtable, 8);
}

uintptr_t UiContext::ScreenManager() const {
    const uintptr_t slot = main_base_ + screen_manager_slot_;
    const uintptr_t manager = Read64(slot);
    if (!IsGameObject(manager)) return 0;
    return manager;
}

uintptr_t UiContext::FocusScreen() const {
    const uintptr_t manager = ScreenManager();
    if (!manager) return 0;
    const uintptr_t box_manager = Read64(manager + kScreenManagerBoxManager);
    if (!LooksLikeObject(box_manager)) return 0;

    for (int i = 0; i < 2; ++i) {
        const uintptr_t control = Read64(box_manager + kBoxManagerControls + 8ull * static_cast<uint64_t>(i));
        if (!LooksLikeObject(control)) continue;
        const uintptr_t node = Read64(control + kControlActiveNode);
        if (!LooksLikeObject(node)) continue;
        const uintptr_t screen = Read64(node + kNodeScreen);
        if (!IsGameObject(screen)) continue;
        if (Read8(screen + kScreenState) != kScreenOpened) continue;
        return screen;
    }
    return 0;
}

bool UiContext::ReadLayoutName(uintptr_t screen, char* out, size_t capacity) const {
    if (!out || capacity == 0) return false;
    out[0] = '\0';
    const uintptr_t layout = Read64(screen + kScreenLayout);
    if (!LooksLikeObject(layout)) return false;
    const uintptr_t name = Read64(layout + kLayoutName);
    if (!LooksLikePointer(name)) return false;

    size_t i = 0;
    while (i + 1 < capacity) {
        const char c = Read8(name + i);
        if (c == '\0') break;
        out[i] = (c >= 0x20 && c <= 0x7e) ? c : '?';
        ++i;
    }
    out[i] = '\0';
    return i != 0;
}

bool UiContext::ReadOpenScreenName(uintptr_t screen, char* out, size_t capacity) const {
    if (!IsGameObject(screen)) return false;
    if (Read8(screen + kScreenState) != kScreenOpened) return false;
    return ReadLayoutName(screen, out, capacity);
}

UiContext::ScanResult UiContext::ScanScreens() const {
    ScanResult result = {false, false, false};
    const uintptr_t manager = ScreenManager();
    if (!manager) return result;

    const int32_t count = static_cast<int32_t>(Read32(manager + kScreenManagerCount));
    if (count <= 0 || count > kMaxScreens) return result;
    const uintptr_t screens = Read64(manager + kScreenManagerScreens);
    if (!LooksLikePointer(screens)) return result;

    bool overlay = false;
    bool background = false;
    for (int32_t i = 0; i < count; ++i) {
        const uintptr_t screen = Read64(screens + 8ull * static_cast<uint64_t>(i));
        char name[kNameCapacity];
        if (!ReadOpenScreenName(screen, name, sizeof name)) continue;

        if (IsKnownMenuOrTransitionName(name)) result.explicit_non_gameplay = true;
        if (StringEquals(name, "ShortCutMainItem_00")) result.ability_menu = true;
        if (StringEquals(name, "AppMenuOverlay_00")) overlay = true;
        if (StringEquals(name, "AppMenuBG_00")) background = true;

        if (has_cache_ && screen == cached_screen_ && StringEquals(name, cached_name_)) {
            result.cache_still_open = true;
        }
    }
    if (overlay && background) result.explicit_non_gameplay = true;
    return result;
}

}  // namespace xac
