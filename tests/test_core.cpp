#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "xac/ability_state.hpp"
#include "xac/input_state.hpp"
#include "xac/option_setting.hpp"
#include "xac/main_module.hpp"
#include "xac/ui_context.hpp"

namespace {

int g_failures;

#define CHECK(condition)                                                                                           \
    do {                                                                                                           \
        if (!(condition)) {                                                                                        \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition);                    \
            ++g_failures;                                                                                          \
        }                                                                                                          \
    } while (false)

template <typename T>
void WriteValue(void* base, size_t offset, T value) {
    std::memcpy(static_cast<unsigned char*>(base) + offset, &value, sizeof value);
}

template <typename T>
T ReadValue(const void* base, size_t offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof value);
    return value;
}

constexpr uint64_t kButtonA = 1ull << 0;
constexpr uint64_t kButtonB = 1ull << 1;
constexpr uint64_t kButtonX = 1ull << 2;
constexpr uint64_t kButtonY = 1ull << 3;
constexpr uint64_t kButtonZR = 1ull << 9;

void TestInputRemapper() {
    using xac::InputRemapper;

    // Gameplay: A becomes X; the other buttons are untouched. Release clears it.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonB, false) == kButtonB);
        CHECK(remapper.Transform(kButtonA | kButtonB, false) == (kButtonX | kButtonB));
        CHECK(remapper.Transform(kButtonA | kButtonB, false) == (kButtonX | kButtonB));
        CHECK(remapper.Transform(kButtonB, false) == kButtonB);
    }

    // Menu: A stays A. A fresh gameplay press after the menu is A becomes X.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, true) == kButtonA);
        CHECK(remapper.Transform(0, true) == 0);
        CHECK(remapper.Transform(kButtonA, false) == kButtonX);
    }

    // Gameplay already has Switch X from Xbox X. That X is never removed or swapped.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonX, false) == kButtonX);
        CHECK(remapper.Transform(kButtonA | kButtonX, false) == kButtonX);
        CHECK(remapper.Transform(kButtonX, false) == kButtonX);
        CHECK(remapper.Transform(kButtonA | kButtonX, true) == (kButtonA | kButtonX));
    }

    // Menu -> gameplay while A is held: no jump until A is released.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, true) == kButtonA);
        CHECK(remapper.Transform(kButtonA, false) == 0);
        CHECK(remapper.Transform(kButtonA, false) == 0);
        CHECK(remapper.Transform(0, false) == 0);
        CHECK(remapper.Transform(kButtonA, false) == kButtonX);
    }

    // Gameplay -> menu while A is held: no confirm until A is released.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, false) == kButtonX);
        CHECK(remapper.Transform(kButtonA, true) == 0);
        CHECK(remapper.Transform(kButtonA, true) == 0);
        CHECK(remapper.Transform(0, true) == 0);
        CHECK(remapper.Transform(kButtonA, true) == kButtonA);
    }

    // A context change while A is up does not suppress the next press.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(0, false) == 0);
        CHECK(remapper.Transform(0, true) == 0);
        CHECK(remapper.Transform(kButtonA, true) == kButtonA);

        InputRemapper second;
        second.Reset();
        CHECK(second.Transform(kButtonA, false) == kButtonX);
        CHECK(second.Transform(0, false) == 0);
        CHECK(second.Transform(0, true) == 0);
        CHECK(second.Transform(kButtonA, true) == kButtonA);
    }

    // A held across repeated context flips stays suppressed until release.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, true) == kButtonA);
        CHECK(remapper.Transform(kButtonA, false) == 0);
        CHECK(remapper.Transform(kButtonA, true) == 0);
        CHECK(remapper.Transform(kButtonA, false) == 0);
        CHECK(remapper.Transform(0, false) == 0);
        CHECK(remapper.Transform(kButtonA, true) == kButtonA);
        CHECK(remapper.Transform(kButtonA, false) == 0);
    }

    // Unrelated buttons and their bits survive menu and gameplay alike.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonB | kButtonY | kButtonZR, false) == (kButtonB | kButtonY | kButtonZR));
        CHECK(remapper.Transform(kButtonB | kButtonY | kButtonZR, true) == (kButtonB | kButtonY | kButtonZR));
    }

    // Game Swap Jump Controls on: A becomes Switch B; B stays B (now the jump button) and X stays X (now run).
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, false, true) == kButtonB);
        CHECK(remapper.Transform(kButtonA | kButtonX, false, true) == (kButtonB | kButtonX));
        CHECK(remapper.Transform(kButtonB | kButtonX | kButtonY, false, true) == (kButtonB | kButtonX | kButtonY));
        CHECK(remapper.Transform(kButtonA, true, true) == kButtonA);
        CHECK(remapper.Transform(kButtonB | kButtonX, true, true) == (kButtonB | kButtonX));
    }

    // A held from the menu into gameplay is suppressed under the on mapping too.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, true, true) == kButtonA);
        CHECK(remapper.Transform(kButtonA, false, true) == 0);
        CHECK(remapper.Transform(kButtonA, false, true) == 0);
        CHECK(remapper.Transform(0, false, true) == 0);
        CHECK(remapper.Transform(kButtonA, false, true) == kButtonB);
    }
}

class FakeScreen {
public:
    FakeScreen(uintptr_t main_base, const char* layout_name) : bytes(0x180, 0), layout(0x38, 0) {
        std::memset(name, 0, sizeof name);
        std::strncpy(name, layout_name, sizeof(name) - 1);
        WriteValue<uint64_t>(bytes.data(), 0, static_cast<uint64_t>(main_base + 0x100));  // vtable in main
        bytes[0x16e] = 2;                                                               // opened
        WriteValue<uint64_t>(bytes.data(), 0x28, reinterpret_cast<uintptr_t>(layout.data()));
        WriteValue<uint64_t>(layout.data(), 0x30, reinterpret_cast<uintptr_t>(name));
    }

    void SetOpen(bool open) { bytes[0x16e] = open ? 2 : 0; }
    void SetName(const char* layout_name) {
        std::memset(name, 0, sizeof name);
        std::strncpy(name, layout_name, sizeof(name) - 1);
    }

    std::vector<uint8_t> bytes;
    std::vector<uint8_t> layout;
    char name[48];
};

class FakeGame {
public:
    FakeGame()
        : main_image(0x4000 / 8, 0),
          screen_manager(0x400, 0),
          box_manager(0x40, 0),
          node(0x28, 0),
          controls0(0x68, 0),
          controls1(0x68, 0) {
        base_address = reinterpret_cast<uintptr_t>(main_image.data());
        WriteValue<uint64_t>(screen_manager.data(), 0, base_address + 0x100);
        WriteValue<uint32_t>(screen_manager.data(), 0x8, 0);
        WriteValue<uint64_t>(screen_manager.data(), 0x10, 0);
        WriteValue<uint64_t>(screen_manager.data(), 0x3f8, reinterpret_cast<uintptr_t>(box_manager.data()));
        WriteValue<uint64_t>(box_manager.data(), 0x28, reinterpret_cast<uintptr_t>(controls0.data()));
        WriteValue<uint64_t>(box_manager.data(), 0x30, reinterpret_cast<uintptr_t>(controls1.data()));
        WriteValue<uint64_t>(controls0.data(), 0x58, 0);
        WriteValue<uint64_t>(controls1.data(), 0x58, 0);
        SetManagerPresent(true);
    }

    void SetManagerPresent(bool present) {
        WriteValue<uint64_t>(static_cast<void*>(reinterpret_cast<unsigned char*>(base_address) + screen_slot), 0,
                             present ? reinterpret_cast<uintptr_t>(screen_manager.data()) : 0);
    }

    void InvalidateManagerVtable() { WriteValue<uint64_t>(screen_manager.data(), 0, 0); }

    FakeScreen* AddScreen(const char* name, bool open = true) {
        screens.push_back(std::make_unique<FakeScreen>(base_address, name));
        FakeScreen* screen = screens.back().get();
        screen->SetOpen(open);
        screen_list.push_back(reinterpret_cast<uintptr_t>(screen->bytes.data()));
        RefreshList();
        return screen;
    }

    void RemoveScreen(FakeScreen* screen) {
        const uintptr_t address = reinterpret_cast<uintptr_t>(screen->bytes.data());
        for (size_t i = 0; i < screen_list.size(); ++i) {
            if (screen_list[i] != address) continue;
            screen_list.erase(screen_list.begin() + static_cast<long>(i));
            for (size_t j = 0; j < screens.size(); ++j) {
                if (screens[j].get() != screen) continue;
                screens.erase(screens.begin() + static_cast<long>(j));
                break;
            }
            break;
        }
        RefreshList();
    }

    void SetFocusOnControl(int index, FakeScreen* screen) {
        std::vector<uint8_t>& control = index == 0 ? controls0 : controls1;
        if (!screen) {
            WriteValue<uint64_t>(control.data(), 0x58, 0);
            return;
        }
        WriteValue<uint64_t>(node.data(), 0x20, reinterpret_cast<uintptr_t>(screen->bytes.data()));
        WriteValue<uint64_t>(control.data(), 0x58, reinterpret_cast<uintptr_t>(node.data()));
    }

    void SetFocus(FakeScreen* screen) { SetFocusOnControl(0, screen); }

    uintptr_t MainBase() const { return base_address; }
    uint64_t MainSize() const { return main_image.size() * sizeof(uint64_t); }
    uintptr_t ScreenSlot() const { return screen_slot; }

private:
    void RefreshList() {
        WriteValue<uint32_t>(screen_manager.data(), 0x8, static_cast<uint32_t>(screen_list.size()));
        WriteValue<uint64_t>(screen_manager.data(), 0x10, reinterpret_cast<uintptr_t>(screen_list.data()));
    }

    static constexpr uintptr_t screen_slot = 0x1000;

    std::vector<uint64_t> main_image;
    std::vector<uint8_t> screen_manager;
    std::vector<uint8_t> box_manager;
    std::vector<uint8_t> node;
    std::vector<uint8_t> controls0;
    std::vector<uint8_t> controls1;
    std::vector<std::unique_ptr<FakeScreen>> screens;
    std::vector<uintptr_t> screen_list;
    uintptr_t base_address;
};

void TestSwapJumpControlsOption() {
    using xac::kSwapJumpControlsFileOffset;
    using xac::ParseSwapJumpControls;
    uint8_t data[kSwapJumpControlsFileOffset + 8] = {};
    const uint32_t key = xac::kSwapJumpControlsKey;
    std::memcpy(data + kSwapJumpControlsFileOffset, &key, sizeof key);
    bool enabled = true;

    uint32_t value = 0;
    std::memcpy(data + kSwapJumpControlsFileOffset + 4, &value, sizeof value);
    CHECK(ParseSwapJumpControls(data, sizeof data, &enabled));
    CHECK(!enabled);

    value = 1;
    std::memcpy(data + kSwapJumpControlsFileOffset + 4, &value, sizeof value);
    CHECK(ParseSwapJumpControls(data, sizeof data, &enabled));
    CHECK(enabled);

    value = 2;
    std::memcpy(data + kSwapJumpControlsFileOffset + 4, &value, sizeof value);
    CHECK(!ParseSwapJumpControls(data, sizeof data, &enabled));

    value = 1;
    std::memcpy(data + kSwapJumpControlsFileOffset + 4, &value, sizeof value);
    CHECK(!ParseSwapJumpControls(data, kSwapJumpControlsFileOffset + 7, &enabled));
    CHECK(!ParseSwapJumpControls(nullptr, sizeof data, &enabled));
    CHECK(!ParseSwapJumpControls(data, sizeof data, nullptr));

    data[kSwapJumpControlsFileOffset] ^= 0x01;
    CHECK(!ParseSwapJumpControls(data, sizeof data, &enabled));
}

void TestKeyMapAndCustomRemapper() {
    using xac::DefaultKeyMap;
    using xac::InputRemapper;
    using xac::KeyAction;
    using xac::KeyMap;
    using xac::ParseKeyMap;

    const KeyMap def = DefaultKeyMap();
    CHECK(def.gameplay[0] == KeyAction::Jump);
    CHECK(def.gameplay[1] == KeyAction::Mirror);
    CHECK(def.gameplay[2] == KeyAction::Mirror);
    CHECK(def.gameplay[3] == KeyAction::Mirror);
    CHECK(def.menu[0] == KeyAction::Confirm);
    CHECK(def.menu[1] == KeyAction::Mirror);
    CHECK(def.menu[2] == KeyAction::Mirror);
    CHECK(def.menu[3] == KeyAction::Mirror);

    const char* text =
        "# Xbox A Jump Confirm key map\n"
        "[gameplay]\n"
        "a = jump\n"
        "b = run\n"
        "x = switch_x\n"
        "y = attack\n"
        "[menu]\n"
        "a = confirm\n"
        "b = cancel\n"
        "x = mirror\n"
        "y = none ; comment\n";
    KeyMap map{};
    CHECK(ParseKeyMap(text, std::strlen(text), &map));
    CHECK(map.gameplay[0] == KeyAction::Jump);
    CHECK(map.gameplay[1] == KeyAction::Run);
    CHECK(map.gameplay[2] == KeyAction::SwitchX);
    CHECK(map.gameplay[3] == KeyAction::Attack);
    CHECK(map.menu[0] == KeyAction::Confirm);
    CHECK(map.menu[1] == KeyAction::Cancel);
    CHECK(map.menu[2] == KeyAction::Mirror);
    CHECK(map.menu[3] == KeyAction::None);

    const char* flat = "GAMEPLAY_X = Jump\nMENU_Y=MIRROR\ngameplay_a=attack\n";
    KeyMap flat_map{};
    CHECK(ParseKeyMap(flat, std::strlen(flat), &flat_map));
    CHECK(flat_map.gameplay[2] == KeyAction::Jump);
    CHECK(flat_map.menu[3] == KeyAction::Mirror);
    CHECK(flat_map.gameplay[0] == KeyAction::Attack);

    const char* bad = "[gameplay]\na = jump\nx = not-an-action\n[unknown]\nfoo\n";
    KeyMap bad_map{};
    CHECK(!ParseKeyMap(bad, std::strlen(bad), &bad_map));
    CHECK(bad_map.gameplay[0] == KeyAction::Jump);
    CHECK(bad_map.gameplay[2] == KeyAction::Mirror);

    const char* empty = "# only comments\n";
    KeyMap empty_map{};
    CHECK(ParseKeyMap(empty, std::strlen(empty), &empty_map));
    CHECK(empty_map.gameplay[0] == KeyAction::Jump);

    // A user who wants B run and X jump regardless of the game's Swap Jump Controls uses the semantic actions.
    const char* normal_text =
        "[gameplay]\na = jump\nb = run\nx = jump\ny = mirror\n"
        "[menu]\na = confirm\nb = cancel\nx = mirror\ny = mirror\n";
    KeyMap normal_map{};
    CHECK(ParseKeyMap(normal_text, std::strlen(normal_text), &normal_map));
    {
        InputRemapper remapper;
        remapper.SetMap(normal_map);
        remapper.Reset();
        CHECK(remapper.Transform(kButtonB, false, false) == kButtonB);  // run on B
        CHECK(remapper.Transform(kButtonX, false, false) == kButtonX);  // jump on X
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, false, true) == kButtonB);   // jump on B
        CHECK(remapper.Transform(kButtonB, false, true) == kButtonX);   // run on X
        CHECK(remapper.Transform(kButtonX, false, true) == kButtonB);   // jump on B
        CHECK(remapper.Transform(kButtonB | kButtonX, false, true) == (kButtonX | kButtonB));
    }

    // A custom A mapping (attack in gameplay, confirm in menu) is suppressed while held across the transition.
    const char* attack_text =
        "[gameplay]\na = attack\n[menu]\na = confirm\n";
    KeyMap attack_map{};
    CHECK(ParseKeyMap(attack_text, std::strlen(attack_text), &attack_map));
    {
        InputRemapper remapper;
        remapper.SetMap(attack_map);
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, true) == kButtonA);
        CHECK(remapper.Transform(kButtonA, false) == 0);
        CHECK(remapper.Transform(kButtonA, false) == 0);
        CHECK(remapper.Transform(0, false) == 0);
        CHECK(remapper.Transform(kButtonA, false) == kButtonY);
    }

    // A mirror button whose target bit does not change across contexts is not suppressed.
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonX, true) == kButtonX);
        CHECK(remapper.Transform(kButtonX, false) == kButtonX);
        CHECK(remapper.Transform(kButtonX, false) == kButtonX);
    }

    // Ability contexts (L ability wheel and active ability mode) use the ordinary menu map unchanged: A stays
    // Switch A (the game's ability confirm/use) and B stays Switch B (cancel).
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, true, false) == kButtonA);
        remapper.Reset();
        CHECK(remapper.Transform(kButtonB, true, false) == kButtonB);
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA | kButtonB, true, false) == (kButtonA | kButtonB));
        remapper.Reset();
        CHECK(remapper.Transform(kButtonX | kButtonY, true, true) == (kButtonX | kButtonY));
    }

    // A held A going from gameplay jump (Switch B with Swap Jump Controls on) into an ability context is suppressed
    // until release; a fresh press is Switch A (confirm/use).
    {
        InputRemapper remapper;
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, false, true) == kButtonB);
        CHECK(remapper.Transform(kButtonA, true, true) == 0);
        CHECK(remapper.Transform(kButtonA, true, true) == 0);
        CHECK(remapper.Transform(0, true, true) == 0);
        CHECK(remapper.Transform(kButtonA, true, true) == kButtonA);
        remapper.Reset();
        CHECK(remapper.Transform(kButtonA, true, false) == kButtonA);
        CHECK(remapper.Transform(kButtonA, false, false) == 0);
        CHECK(remapper.Transform(0, false, false) == 0);
        CHECK(remapper.Transform(kButtonA, false, false) == kButtonX);
    }
}

void TestUiContext() {
    // No manager: gameplay.
    {
        FakeGame game;
        game.SetManagerPresent(false);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(!context.IsMenu());
        CHECK(!context.IsAbilityMenu());
    }

    // The manager object itself is not valid when its vtable is not in main.
    {
        FakeGame game;
        game.InvalidateManagerVtable();
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(!context.IsMenu());
        CHECK(!context.IsAbilityMenu());
    }

    // A focus box on an ordinary menu screen is a menu.
    {
        FakeGame game;
        FakeScreen* menu = game.AddScreen("Inventory_00");
        game.SetFocus(menu);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
        CHECK(!context.IsAbilityMenu());
    }

    // Both box cursor controls are checked; the second one can be the active focus target.
    {
        FakeGame game;
        FakeScreen* menu = game.AddScreen("Inventory_00");
        game.SetFocusOnControl(0, nullptr);
        game.SetFocusOnControl(1, menu);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
    }

    // A cache entry is dropped when the screen pointer is reused for another layout.
    {
        FakeGame game;
        FakeScreen* menu = game.AddScreen("Inventory_00");
        game.SetFocus(menu);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
        game.SetFocus(nullptr);
        menu->SetName("OtherMenu_00");
        CHECK(!context.IsMenu());
    }

    // A closed explicit screen is not a menu.
    {
        FakeGame game;
        game.AddScreen("Title_00", false);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(!context.IsMenu());
    }

    // The L ability wheel is a menu: on game 1.4.3 it opens without a focus box (open-screen scan), and a focus on
    // it is also a menu. The D-pad quick-select strips, Autobuild list and Purah Pad camera stay gameplay.
    {
        FakeGame game;
        FakeScreen* wheel = game.AddScreen("ShortCutMainItem_00");
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
        CHECK(context.IsAbilityMenu());
        wheel->SetOpen(false);
        CHECK(!context.IsMenu());
        CHECK(!context.IsAbilityMenu());
    }
    {
        FakeGame game;
        FakeScreen* wheel = game.AddScreen("ShortCutMainItem_00");
        game.SetFocus(wheel);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
        CHECK(context.IsAbilityMenu());
    }
    for (const char* name : {"ShortCut_00", "AutoBuilder_00", "CameraPointer_00"}) {
        FakeGame game;
        FakeScreen* screen = game.AddScreen(name);
        game.SetFocus(screen);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(!context.IsMenu());
        CHECK(!context.IsAbilityMenu());
    }

    // Known menu/transition screens are menus even without a focus box. LoadingFade_00 / EventFade_00 are included
    // so a held A does not become a jump on the frame a fade ends.
    for (const char* name : {"Title_00", "Pouch_00", "SystemLoadList_00", "SystemSaveLoad_00", "LoadingFade_00",
                             "EventFade_00", "ShortCutMainItem_00"}) {
        FakeGame game;
        game.AddScreen(name);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
        const bool ability = std::strcmp(name, "ShortCutMainItem_00") == 0;
        CHECK(context.IsAbilityMenu() == ability);
    }

    // The HUD is not a menu.
    {
        FakeGame game;
        game.AddScreen("PlayerStatus_00");
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(!context.IsMenu());
    }

    // A gameplay focus screen keeps gameplay semantics even when a Purah Pad frame/background is also listed (for
    // example while the two fade into each other).
    {
        FakeGame game;
        game.AddScreen("AppMenuOverlay_00");
        game.AddScreen("AppMenuBG_00");
        FakeScreen* camera = game.AddScreen("CameraPointer_00");
        game.SetFocus(camera);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(!context.IsMenu());
        CHECK(!context.IsAbilityMenu());
    }

    // A menu focus box can disappear for a frame while the same screen is still open (a tab switch or a popup).
    {
        FakeGame game;
        FakeScreen* menu = game.AddScreen("Inventory_00");
        game.SetFocus(menu);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
        game.SetFocus(nullptr);
        CHECK(context.IsMenu());
        menu->SetOpen(false);
        CHECK(!context.IsMenu());
    }

    // A closed menu screen no longer counts even if it stays in the screen list.
    {
        FakeGame game;
        FakeScreen* menu = game.AddScreen("Shop_00");
        menu->SetOpen(false);
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(!context.IsMenu());
    }

    // MessageDialog_00 has no focus box of its own.
    {
        FakeGame game;
        game.AddScreen("MessageDialog_00");
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
    }

    // The Purah Pad frame and background are a menu (inventory, map, System) without a focus box. The Scope opens
    // the frame and the map without the background and is gameplay.
    {
        FakeGame game;
        game.AddScreen("AppMenuOverlay_00");
        game.AddScreen("AppMenuBG_00");
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
    }
    {
        FakeGame game;
        game.AddScreen("AppMenuOverlay_00");
        game.AddScreen("AppMap_00");
        game.AddScreen("CameraPointer_00");
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(!context.IsMenu());
    }
    {
        FakeGame game;
        game.AddScreen("AppMenuOverlay_00");
        game.AddScreen("AppMap_00");
        game.AddScreen("AppMenuBG_00");
        xac::UiContext context;
        context.Initialize(game.MainBase(), game.MainSize(), game.ScreenSlot());
        CHECK(context.IsMenu());
    }
}

void TestAbilityState() {
    struct FakeAbility {
        std::vector<uint8_t> main_image, root, unit, proc, comps, action_state, slots[5];

        FakeAbility()
            : main_image(0x200, 0),
              root(0x40, 0),
              unit(0x50, 0),
              proc(0x230, 0),
              comps(0x160, 0),
              action_state(0x220, 0) {
            for (int i = 0; i < 5; ++i) slots[i].assign(0x50, 0);
            const uintptr_t base = reinterpret_cast<uintptr_t>(main_image.data());
            const uintptr_t vtable = base + 0x100;
            WriteValue<uint64_t>(root.data(), 0, vtable);
            WriteValue<uint64_t>(proc.data(), 0, vtable);
            WriteValue<uint64_t>(action_state.data(), 0, vtable);

            // main+0x80 -> root variable at main+0x180 -> root object
            WriteValue<uint64_t>(main_image.data(), 0x80, base + 0x180);
            WriteValue<uint64_t>(main_image.data(), 0x180, reinterpret_cast<uintptr_t>(root.data()));

            WriteValue<uint64_t>(root.data(), 0x28, reinterpret_cast<uintptr_t>(unit.data()));
            WriteValue<int32_t>(root.data(), 0x30, 324);  // link id
            WriteValue<int32_t>(unit.data(), 0x48, 324);
            WriteValue<uint64_t>(unit.data(), 0x40, reinterpret_cast<uintptr_t>(proc.data()));
            WriteValue<int32_t>(proc.data(), 0x24, 4);  // not 7..11 (deleted)
            WriteValue<uint64_t>(proc.data(), 0x228, reinterpret_cast<uintptr_t>(comps.data()));
            WriteValue<uint64_t>(comps.data(), 0x158, reinterpret_cast<uintptr_t>(action_state.data()));
            for (int i = 0; i < 5; ++i) {
                WriteValue<uint64_t>(action_state.data(), 0x1f0 + 8 * static_cast<size_t>(i),
                                     reinterpret_cast<uintptr_t>(slots[i].data()));
            }
        }

        uintptr_t MainBase() const { return reinterpret_cast<uintptr_t>(main_image.data()); }
        uint64_t MainSize() const { return main_image.size(); }
        void SetVerb(int slot, int32_t at28, int32_t at4c = 0) {
            WriteValue<int32_t>(slots[slot].data(), 0x28, at28);
            WriteValue<int32_t>(slots[slot].data(), 0x4c, at4c);
        }
    };

    {
        FakeAbility game;
        xac::AbilityState state;
        state.Initialize(game.MainBase(), game.MainSize(), 0x80);
        CHECK(!state.IsUsingAbility());
        game.SetVerb(1, 61);
        CHECK(state.IsUsingAbility());
        game.SetVerb(1, 0);
        CHECK(!state.IsUsingAbility());

        // VERB_INVALID at +0x28 falls back to +0x4c.
        game.SetVerb(0, 284, 61);
        CHECK(state.IsUsingAbility());
        game.SetVerb(0, 0);

        // Deleted player proc states 7..11 read as not using an ability.
        WriteValue<int32_t>(game.proc.data(), 0x24, 7);
        game.SetVerb(1, 61);
        CHECK(!state.IsUsingAbility());
        WriteValue<int32_t>(game.proc.data(), 0x24, 4);
        CHECK(state.IsUsingAbility());

        // Mismatched unit id, missing root and missing main data are safe false.
        WriteValue<int32_t>(game.unit.data(), 0x48, 325);
        CHECK(!state.IsUsingAbility());
        WriteValue<int32_t>(game.unit.data(), 0x48, 324);
        WriteValue<uint64_t>(game.main_image.data(), 0x180, 0);
        CHECK(!state.IsUsingAbility());

        xac::AbilityState short_main;
        short_main.Initialize(game.MainBase(), 0x80, 0x80);
        CHECK(!short_main.IsUsingAbility());
        xac::AbilityState missing;
        missing.Initialize(0, 0);
        CHECK(!missing.IsUsingAbility());
    }
}

void TestModuleParser() {
    std::vector<uint64_t> image(0x2000 / 8, 0);
    void* memory = image.data();
    const uintptr_t base = reinterpret_cast<uintptr_t>(image.data());

    WriteValue<uint32_t>(memory, 4, 0x100);  // MOD0 offset
    WriteValue<uint32_t>(memory, 0x100, 0x30444f4du);  // "MOD0"
    WriteValue<int32_t>(memory, 0x104, 0x100);         // dynamic at 0x200

    const uint64_t symtab = 0x400;
    const uint64_t strtab = 0x600;
    const uint64_t rela = 0x800;
    const uint64_t jmprel = 0x900;

    struct Dynamic {
        uint64_t tag;
        uint64_t value;
    };
    const Dynamic dynamic[] = {
        {6, symtab},          // DT_SYMTAB
        {5, strtab},          // DT_STRTAB
        {23, jmprel},         // DT_JMPREL
        {2, 2 * 24},          // DT_PLTRELSZ
        {7, rela},            // DT_RELA
        {8, 24},              // DT_RELASZ
        {0, 0},               // DT_NULL
    };
    for (size_t i = 0; i < sizeof(dynamic) / sizeof(dynamic[0]); ++i) {
        WriteValue<uint64_t>(memory, 0x200 + i * 16, dynamic[i].tag);
        WriteValue<uint64_t>(memory, 0x208 + i * 16, dynamic[i].value);
    }

    const char strtab_bytes[] = "\0foo\0bar\0";
    std::memcpy(static_cast<unsigned char*>(memory) + strtab, strtab_bytes, sizeof strtab_bytes);

    // Symbol 1 = foo, symbol 2 = bar. Each Elf64_Sym is 24 bytes.
    WriteValue<uint32_t>(memory, symtab + 1 * 24, 1);
    WriteValue<uint32_t>(memory, symtab + 2 * 24, 5);

    // One JUMP_SLOT per symbol, plus a non-JUMP_SLOT relocation that must be ignored.
    WriteValue<uint64_t>(memory, jmprel + 0 * 24, 0xa00);
    WriteValue<uint64_t>(memory, jmprel + 0 * 24 + 8, (uint64_t{1} << 32) | 1026);
    WriteValue<uint64_t>(memory, jmprel + 1 * 24, 0xa08);
    WriteValue<uint64_t>(memory, jmprel + 1 * 24 + 8, (uint64_t{2} << 32) | 1026);
    WriteValue<uint64_t>(memory, rela, 0xa10);
    WriteValue<uint64_t>(memory, rela + 8, (uint64_t{1} << 32) | 1025);  // GLOB_DAT, not JUMP_SLOT

    uintptr_t slot = 0;
    CHECK(xac::FindJumpSlot(base, image.size() * sizeof(uint64_t), "foo", &slot));
    CHECK(slot == base + 0xa00);
    CHECK(xac::FindJumpSlot(base, image.size() * sizeof(uint64_t), "bar", &slot));
    CHECK(slot == base + 0xa08);
    CHECK(!xac::FindJumpSlot(base, image.size() * sizeof(uint64_t), "baz", &slot));

    const uintptr_t value = static_cast<uintptr_t>(0x700012345678ull);
    CHECK(xac::PatchPointer(base + 0xa00, value));
    CHECK(ReadValue<uint64_t>(memory, 0xa00) == value);
    CHECK(!xac::PatchPointer(base + 0xa01, value));

    WriteValue<uint32_t>(memory, 0x100, 0);  // break MOD0
    CHECK(!xac::FindJumpSlot(base, image.size() * sizeof(uint64_t), "foo", &slot));
}

}  // namespace

int main() {
    TestInputRemapper();
    TestSwapJumpControlsOption();
    TestKeyMapAndCustomRemapper();
    TestUiContext();
    TestAbilityState();
    TestModuleParser();
    if (g_failures != 0) {
        std::fprintf(stderr, "%d check(s) failed\n", g_failures);
        return 1;
    }
    std::printf("all core tests passed\n");
    return 0;
}
