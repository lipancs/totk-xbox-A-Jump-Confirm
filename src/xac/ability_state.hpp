#pragma once

#include <stddef.h>
#include <stdint.h>

namespace xac {

// TotK 1.4.3: the player root slot in main and the player action verbs.
constexpr uintptr_t kPlayerRootSlot143 = 0x3969918ull;

// Reads the game's player action state (TotK 1.4.3) to answer whether Link is currently using an ability
// (Ascend, Ultrahand, Recall, ...). The state is the same "using a special power" action TOTKRecomp's ability
// camera reads: player root main+0x3969918, link +0x20, action-state slots +0x1f0 with action verbs at +0x28.
// The object is plain data and reads loaded game memory; it calls no game code.
class AbilityState {
public:
    void Initialize(uintptr_t main_base, uintptr_t main_size, uintptr_t player_root_slot = kPlayerRootSlot143);
    bool IsUsingAbility() const;

private:
    bool IsMainPointer(uintptr_t address, uint64_t length) const;
    bool IsGameObject(uintptr_t address) const;
    uintptr_t Read64(uintptr_t address) const;
    int32_t Read32(uintptr_t address) const;

    uintptr_t main_base_;
    uintptr_t main_size_;
    uintptr_t player_root_slot_;
    bool initialized_;
};

}  // namespace xac
