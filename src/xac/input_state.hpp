#pragma once

#include <stdint.h>

#include "xac/key_map.hpp"

namespace xac {

// Pure controller-state remapping for the Xbox A Jump Confirm MOD.
//
// The four physical Xbox face buttons (the low four Switch bits: A, B, X, Y) are mapped through a KeyMap. The default
// map is A -> the game's jump action in gameplay and A -> confirm in a menu, with B/X/Y keeping their native mapping.
// A user can change this map in romfs:/xac.ini without rebuilding the plugin.
//
// One InputRemapper belongs to one npad state stream (the full-key or the handheld call). A context change while a
// button is held cannot be allowed to produce a fresh action on either side of the change: a held button whose mapped
// target changes is suppressed until it is released. This is what avoids a jump when a menu closes with A held and a
// confirm when a menu opens with A held. The same rule applies to every configured button.
//
// The L ability wheel and the player's active ability mode are menu contexts: they use the configured menu map the
// same way as the game's ordinary menus. The game's native ability controls are A = use/confirm and B = cancel, so
// the default menu map keeps A on Switch A and B on Switch B there.
class InputRemapper {
public:
    InputRemapper();

    void Reset();
    void SetMap(const KeyMap& map);

    // raw: the npad buttons after the original GetNpadStates. menu: true for an in-game menu context, including the
    // L ability wheel and an active ability mode.
    // jump_is_b: true when the game's "Swap Jump Controls" option is on (jump is Switch B, run is Switch X).
    uint64_t Transform(uint64_t raw, bool menu, bool jump_is_b = false);

private:
    KeyMap map_;
    bool has_context_;
    uint8_t previous_faces_;
    uint8_t previous_target_[4];
    uint8_t suppressed_faces_;
};

}  // namespace xac
