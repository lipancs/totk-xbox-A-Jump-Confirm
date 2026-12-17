#include "xac/ability_state.hpp"

namespace xac {
namespace {

constexpr int32_t kVerbUseSpecialPower = 61;
constexpr int32_t kVerbInvalid = 284;

bool LooksLikePointer(uintptr_t address) {
    return address >= 0x10000 && address < (1ull << 47) && (address & 7) == 0;
}

}  // namespace

void AbilityState::Initialize(uintptr_t main_base, uintptr_t main_size, uintptr_t player_root_slot) {
    main_base_ = main_base;
    main_size_ = main_size;
    player_root_slot_ = player_root_slot;
    initialized_ = main_base != 0 && main_size != 0 && player_root_slot + 8 > player_root_slot;
}

bool AbilityState::IsMainPointer(uintptr_t address, uint64_t length) const {
    if (!initialized_ || address < main_base_) return false;
    const uint64_t offset = static_cast<uint64_t>(address - main_base_);
    return offset <= main_size_ && length <= main_size_ - offset;
}

uintptr_t AbilityState::Read64(uintptr_t address) const {
    return *reinterpret_cast<const uintptr_t*>(address);
}

int32_t AbilityState::Read32(uintptr_t address) const {
    return *reinterpret_cast<const int32_t*>(address);
}

bool AbilityState::IsGameObject(uintptr_t address) const {
    if (!LooksLikePointer(address)) return false;
    const uintptr_t vtable = Read64(address);
    return IsMainPointer(vtable, 8);
}

bool AbilityState::IsUsingAbility() const {
    if (!initialized_ || !IsMainPointer(main_base_ + player_root_slot_, 8)) return false;

    const uintptr_t root_var = Read64(main_base_ + player_root_slot_);
    if (!IsMainPointer(root_var, 8)) return false;
    const uintptr_t root = Read64(root_var);
    if (!IsGameObject(root)) return false;

    const uintptr_t link = root + 0x20;
    const uintptr_t unit = Read64(link + 8);
    const int32_t id = Read32(link + 0x10);
    if (id == -1 || !LooksLikePointer(unit)) return false;
    if (Read32(unit + 0x48) != id) return false;

    const uintptr_t proc = Read64(unit + 0x40);
    if (!IsGameObject(proc)) return false;
    const int32_t proc_state = Read32(proc + 0x24);
    if (proc_state >= 7 && proc_state <= 11) return false;  // deleted while 7..11

    const uintptr_t comps = Read64(proc + 0x228);
    if (!LooksLikePointer(comps)) return false;
    const uintptr_t action_state = Read64(comps + 0x158);
    if (!IsGameObject(action_state)) return false;

    for (uint64_t i = 0; i < 5; ++i) {
        const uintptr_t slot = Read64(action_state + 0x1f0 + 8 * i);
        if (!LooksLikePointer(slot)) continue;
        int32_t verb = Read32(slot + 0x28);
        if (verb == kVerbInvalid) verb = Read32(slot + 0x4c);
        if (verb == kVerbUseSpecialPower) return true;
    }
    return false;
}

}  // namespace xac
