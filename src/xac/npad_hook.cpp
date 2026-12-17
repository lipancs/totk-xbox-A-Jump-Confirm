#include "xac/npad_hook.hpp"

#include <stddef.h>
#include <stdint.h>

#include "xac/input_state.hpp"
#include "xac/key_map.hpp"
#include "xac/option_setting.hpp"
#include "xac/main_module.hpp"
#include "xac/ability_state.hpp"
#include "xac/ui_context.hpp"

extern "C" {
#include "lib/nx/kernel/svc.h"
}
#include "nn/hid.h"
#include "nn/oe.h"

// The game's save mount APIs (nn::fs), resolved by TOTKRecomp's host filesystem. FileHandle is the SDK's 8-byte
// by-value handle. Only read-only calls are used.
namespace nn::fs {
struct FileHandle {
    uint64_t handle;
};
uint32_t OpenFile(FileHandle* out, const char* path, int mode);
uint32_t ReadFile(uint64_t* out, FileHandle handle, int64_t offset, void* buffer, uint64_t size);
uint32_t CloseFile(FileHandle handle);
}  // namespace nn::fs

namespace xac {
namespace {

constexpr const char* kFullKeySymbol = "_ZN2nn3hid13GetNpadStatesEPNS0_16NpadFullKeyStateEiRKj";
constexpr const char* kHandheldSymbol = "_ZN2nn3hid13GetNpadStatesEPNS0_17NpadHandheldStateEiRKj";

// Layout of nn::hid NpadFullKeyState / NpadHandheldState (0x28 bytes). The button word is at offset 8.
struct RawNpadState {
    uint64_t sampling_number;
    uint64_t buttons;
    int32_t left_x;
    int32_t left_y;
    int32_t right_x;
    int32_t right_y;
    uint32_t attributes;
    uint32_t reserved;
};

static_assert(sizeof(RawNpadState) == 0x28, "Npad state layout");
static_assert(offsetof(RawNpadState, buttons) == 8, "Npad buttons offset");

UiContext g_ui;
AbilityState g_ability;
InputRemapper g_full_key;
InputRemapper g_handheld;
bool g_active;
bool g_context_traced;
bool g_last_menu;
bool g_last_ability;
bool g_last_ability_mode;
bool g_option_attempted;
bool g_option_have_value;
bool g_jump_is_b;
bool g_option_failure_logged;
bool g_keymap_loaded;
bool g_keymap_attempted;
bool g_keymap_failure_logged;

void Log(const char* text);

// Tears of the Kingdom 1.4.3: "Swap Jump Controls" is the boolean at option.sav 0x30 (key 0xef35e764), value at 0x34.
// The game writes it while the option menu is open, so it is read on the first pad read and again whenever a game
// menu returns to gameplay. The save mount is the host's working copy, so a change made in the options menu is seen
// before the next gameplay read.
bool ReadSwapJumpControls(bool* enabled) {
    nn::fs::FileHandle handle{};
    if (nn::fs::OpenFile(&handle, "save:/option.sav", 1) != 0) return false;
    uint8_t data[kSwapJumpControlsFileOffset + 8] = {};
    uint64_t read = 0;
    const uint32_t result = nn::fs::ReadFile(&read, handle, 0, data, sizeof data);
    nn::fs::CloseFile(handle);
    if (result != 0 || read < sizeof data) return false;
    return ParseSwapJumpControls(data, sizeof data, enabled);
}

// romfs:/xac.ini is an added RomFS file shipped with the MOD. TOTKRecomp records the file's identity at start and
// stops the game if an overlay file changes while it runs, so this is read once per game start; edit it and restart
// the game (no rebuild). The option.sav setting below is different: it is read again when leaving a game menu.
bool ReadKeyMap(KeyMap* map, bool* invalid_entries) {
    *map = DefaultKeyMap();
    *invalid_entries = false;
    // The game mounts its RomFS as "content" (TOTK's nn::fs MountRom call); "rom"/"romfs" are fallbacks for other
    // TOTKRecomp builds/test harnesses. The added file is the MOD's romfs/xac.ini at the RomFS root.
    static const char* const paths[] = {"content:/xac.ini", "rom:/xac.ini", "romfs:/xac.ini"};
    for (const char* path : paths) {
        nn::fs::FileHandle handle{};
        if (nn::fs::OpenFile(&handle, path, 1) != 0) continue;
        char data[2048] = {};
        uint64_t read = 0;
        const uint32_t result = nn::fs::ReadFile(&read, handle, 0, data, sizeof data);
        nn::fs::CloseFile(handle);
        if (result != 0 || read == 0) return false;
        *invalid_entries = !ParseKeyMap(data, static_cast<size_t>(read), map);
        return true;
    }
    return false;
}

void LoadKeyMap() {
    if (g_keymap_loaded) return;
    KeyMap map{};
    bool invalid_entries = false;
    if (ReadKeyMap(&map, &invalid_entries)) {
        g_full_key.SetMap(map);
        g_handheld.SetMap(map);
        g_keymap_loaded = true;
        if (invalid_entries) {
            Log("xac: keymap has invalid entries; valid entries applied\n");
        } else {
            Log("xac: keymap loaded\n");
        }
    } else if (!g_keymap_failure_logged) {
        g_keymap_failure_logged = true;
        Log("xac: cannot read content:/xac.ini; using the default keymap\n");
    }
}

void RefreshJumpOption(bool entering_gameplay) {
    if (!g_option_attempted || entering_gameplay) {
        g_option_attempted = true;
        bool enabled = false;
        if (ReadSwapJumpControls(&enabled)) {
            if (!g_option_have_value || enabled != g_jump_is_b) {
                Log(enabled ? "xac: game Swap Jump Controls on\n" : "xac: game Swap Jump Controls off\n");
            }
            g_option_have_value = true;
            g_jump_is_b = enabled;
        } else if (!g_option_failure_logged) {
            g_option_failure_logged = true;
            Log("xac: cannot read save:/option.sav; using the previous jump mapping\n");
        }
    }
}

void Log(const char* text) {
    uint64_t length = 0;
    while (text[length] != '\0') ++length;
    if (length != 0) svcOutputDebugString(text, length);
}

bool IsSupportedGameVersion() {
    nn::oe::DisplayVersion version{};
    nn::oe::GetDisplayVersion(&version);
    const char* value = version.name;
    return value[0] == '1' && value[1] == '.' && value[2] == '4' && value[3] == '.' && value[4] == '3' &&
           value[5] == '\0';
}

void Transform(void* out, int count, InputRemapper& remapper) {
    if (!g_active || count <= 0 || !out) return;
    const bool menu = g_ui.IsMenu();
    const bool ability_menu = menu && g_ui.IsAbilityMenu();
    const bool ability_mode = !menu && g_ability.IsUsingAbility();
    const bool context_menu = menu || ability_mode;
    const bool entering_gameplay = g_context_traced && g_last_menu && !menu;
    if (!g_keymap_loaded && (!g_keymap_attempted || entering_gameplay)) {
        g_keymap_attempted = true;
        LoadKeyMap();
    }
    RefreshJumpOption(entering_gameplay);
    if (!g_context_traced || menu != g_last_menu || ability_menu != g_last_ability ||
        ability_mode != g_last_ability_mode) {
        Log(ability_menu  ? "xac: context ability menu\n"
            : ability_mode ? "xac: context ability mode\n"
            : menu         ? "xac: context menu\n"
                           : "xac: context gameplay\n");
        g_context_traced = true;
        g_last_menu = menu;
        g_last_ability = ability_menu;
        g_last_ability_mode = ability_mode;
    }
    RawNpadState* state = reinterpret_cast<RawNpadState*>(out);
    state->buttons = remapper.Transform(state->buttons, context_menu, g_jump_is_b);
}

}  // namespace

extern "C" __attribute__((visibility("default"))) void xac_get_npad_states_full_key(void* out, int count,
                                                                                    const uint32_t* id) {
    nn::hid::GetNpadStates(static_cast<nn::hid::NpadFullKeyState*>(out), count, *id);
    Transform(out, count, g_full_key);
}

extern "C" __attribute__((visibility("default"))) void xac_get_npad_states_handheld(void* out, int count,
                                                                                   const uint32_t* id) {
    nn::hid::GetNpadStates(static_cast<nn::hid::NpadHandheldState*>(out), count, *id);
    Transform(out, count, g_handheld);
}

bool InstallNpadHooks(uintptr_t main_base, uintptr_t main_size) {
    Log("xac: Xbox A Jump Confirm init\n");
    if (!main_base || !main_size) {
        Log("xac: main module is unavailable; idle\n");
        return false;
    }
    if (!IsSupportedGameVersion()) {
        Log("xac: game is not 1.4.3; idle\n");
        return false;
    }

    g_ui.Initialize(main_base, main_size, kScreenManagerSlot143);
    g_ability.Initialize(main_base, main_size);
    g_full_key.Reset();
    g_handheld.Reset();
    g_option_attempted = false;
    g_option_have_value = false;
    g_jump_is_b = false;
    g_option_failure_logged = false;
    g_keymap_loaded = false;
    g_keymap_attempted = false;
    g_keymap_failure_logged = false;

    uintptr_t full_key_slot = 0;
    uintptr_t handheld_slot = 0;
    const bool have_full_key = FindJumpSlot(main_base, main_size, kFullKeySymbol, &full_key_slot);
    const bool have_handheld = FindJumpSlot(main_base, main_size, kHandheldSymbol, &handheld_slot);

    bool installed = false;
    if (have_full_key &&
        PatchPointer(full_key_slot, reinterpret_cast<uintptr_t>(&xac_get_npad_states_full_key))) {
        Log("xac: full-key GetNpadStates hooked\n");
        installed = true;
    }
    if (have_handheld &&
        PatchPointer(handheld_slot, reinterpret_cast<uintptr_t>(&xac_get_npad_states_handheld))) {
        Log("xac: handheld GetNpadStates hooked\n");
        installed = true;
    }

    if (!installed) {
        Log("xac: no GetNpadStates GOT slot was hooked; idle\n");
        return false;
    }
    g_active = true;
    return true;
}

}  // namespace xac
