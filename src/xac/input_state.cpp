#include "xac/input_state.hpp"

namespace xac {
namespace {

constexpr uint8_t kFaceMask = 0x0f;  // Switch A, B, X, Y in the low four bits
constexpr uint8_t kSwitchA = 1u << 0;
constexpr uint8_t kSwitchB = 1u << 1;
constexpr uint8_t kSwitchX = 1u << 2;
constexpr uint8_t kSwitchY = 1u << 3;

uint8_t TargetBits(KeyAction action, uint8_t physical, bool jump_is_b) {
    switch (action) {
        case KeyAction::Mirror: return static_cast<uint8_t>(1u << physical);
        case KeyAction::Jump: return jump_is_b ? kSwitchB : kSwitchX;
        case KeyAction::Run: return jump_is_b ? kSwitchX : kSwitchB;
        case KeyAction::Attack: return kSwitchY;
        case KeyAction::Confirm: return kSwitchA;
        case KeyAction::Cancel: return kSwitchB;
        case KeyAction::None: return 0;
        case KeyAction::SwitchA: return kSwitchA;
        case KeyAction::SwitchB: return kSwitchB;
        case KeyAction::SwitchX: return kSwitchX;
        case KeyAction::SwitchY: return kSwitchY;
    }
    return 0;
}

}  // namespace

InputRemapper::InputRemapper() : map_(DefaultKeyMap()) { Reset(); }

void InputRemapper::Reset() {
    has_context_ = false;
    previous_faces_ = 0;
    suppressed_faces_ = 0;
    for (int i = 0; i < 4; ++i) previous_target_[i] = 0;
}

void InputRemapper::SetMap(const KeyMap& map) { map_ = map; }

uint64_t InputRemapper::Transform(uint64_t raw, bool menu, bool jump_is_b) {
    const KeyAction* actions = menu ? map_.menu : map_.gameplay;
    const uint8_t down = static_cast<uint8_t>(raw & kFaceMask);
    uint8_t target[4];

    for (uint8_t i = 0; i < 4; ++i) target[i] = TargetBits(actions[i], i, jump_is_b);

    // A held button whose target changes (for example A's gameplay jump becoming a menu confirm, or a game setting
    // change) is suppressed until it is released. A fresh press on the transition poll is still allowed.
    if (has_context_) {
        for (uint8_t i = 0; i < 4; ++i) {
            const uint8_t bit = static_cast<uint8_t>(1u << i);
            if ((previous_faces_ & bit) && previous_target_[i] != target[i]) suppressed_faces_ |= bit;
        }
    }
    for (uint8_t i = 0; i < 4; ++i) {
        const uint8_t bit = static_cast<uint8_t>(1u << i);
        if (!(down & bit)) suppressed_faces_ &= static_cast<uint8_t>(~bit);
    }

    uint64_t out = raw & ~static_cast<uint64_t>(kFaceMask);
    for (uint8_t i = 0; i < 4; ++i) {
        const uint8_t bit = static_cast<uint8_t>(1u << i);
        if ((down & bit) && !(suppressed_faces_ & bit)) out |= target[i];
    }

    previous_faces_ = down;
    for (int i = 0; i < 4; ++i) previous_target_[i] = target[i];
    has_context_ = true;
    return out;
}

}  // namespace xac
