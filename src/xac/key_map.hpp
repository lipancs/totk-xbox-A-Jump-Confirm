#pragma once

#include <stddef.h>
#include <stdint.h>

namespace xac {

// Actions a physical Xbox face button can be mapped to.
//
//   Mirror    the native Switch bit of this physical button (the game's own mapping; honours its Swap Jump Controls)
//   Jump      the game's current jump action: Switch X normally, Switch B with Swap Jump Controls on
//   Run       the game's current run/sprint action: Switch B normally, Switch X with Swap Jump Controls on
//   Attack    Switch Y
//   Confirm   Switch A
//   Cancel    Switch B (the game's menu cancel button)
//   None      suppress the button
//   SwitchA/B/X/Y   a literal Switch button, independent of the game's Swap Jump Controls
enum class KeyAction : uint8_t {
    Mirror,
    Jump,
    Run,
    Attack,
    Confirm,
    Cancel,
    None,
    SwitchA,
    SwitchB,
    SwitchX,
    SwitchY,
};

// Physical face buttons in the order of the low four Switch bits: Xbox A, B, X, Y.
enum class FaceButton : uint8_t { A = 0, B = 1, X = 2, Y = 3 };
enum class KeyContext : uint8_t { Gameplay = 0, Menu = 1 };

struct KeyMap {
    KeyAction gameplay[4];
    KeyAction menu[4];
};

// The MOD's default: in gameplay A is the game's jump action and B/X/Y keep their native mapping; in menus A confirms
// and B/X/Y keep their native mapping. This is the behaviour before key mapping became configurable.
KeyMap DefaultKeyMap();

// Parses a romfs:/xac.ini style file from text/size. out starts as the default map and every valid entry is applied;
// the return value is false if any line or entry was invalid. Section headers [gameplay]/[menu] and flat
// gameplay_a/menu_a keys are both accepted.
bool ParseKeyMap(const char* text, size_t size, KeyMap* out);

}  // namespace xac
