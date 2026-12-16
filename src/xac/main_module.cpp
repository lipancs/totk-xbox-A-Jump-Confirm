#include "xac/main_module.hpp"

namespace xac {
namespace {

constexpr uint64_t kDtNull = 0;
constexpr uint64_t kDtPltRelSz = 2;
constexpr uint64_t kDtStrTab = 5;
constexpr uint64_t kDtSymTab = 6;
constexpr uint64_t kDtRela = 7;
constexpr uint64_t kDtRelaSz = 8;
constexpr uint64_t kDtJmpRel = 23;
constexpr uint32_t kRAarch64JumpSlot = 1026;
constexpr uint32_t kMod0Magic = 0x30444f4du;  // "MOD0" in little-endian order
constexpr uint64_t kElf64SymSize = 24;
constexpr uint64_t kElf64RelaSize = 24;

struct Elf64Sym {
    uint32_t name;
    uint8_t info;
    uint8_t other;
    uint16_t shndx;
    uint64_t value;
    uint64_t size;
};

struct Elf64Rela {
    uint64_t offset;
    uint64_t info;
    int64_t addend;
};

static_assert(sizeof(Elf64Sym) == kElf64SymSize, "Elf64_Sym layout");
static_assert(sizeof(Elf64Rela) == kElf64RelaSize, "Elf64_Rela layout");

inline uint32_t Read32(uintptr_t address) {
    uint32_t value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address), sizeof value);
    return value;
}

inline int32_t ReadS32(uintptr_t address) {
    int32_t value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address), sizeof value);
    return value;
}

inline uint64_t Read64(uintptr_t address) {
    uint64_t value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address), sizeof value);
    return value;
}

inline bool InRange(uintptr_t base, uint64_t size, uintptr_t address, uint64_t length) {
    if (size < length) return false;
    if (address < base) return false;
    const uint64_t offset = static_cast<uint64_t>(address - base);
    return offset <= size - length;
}

bool StringEquals(const char* value, uintptr_t end, const char* expected) {
    uintptr_t address = reinterpret_cast<uintptr_t>(value);
    while (true) {
        if (address >= end) return false;
        const char c = *reinterpret_cast<const char*>(address);
        const char e = *expected;
        if (c != e) return false;
        if (c == '\0') return true;
        ++address;
        ++expected;
    }
}

}  // namespace

bool FindJumpSlot(uintptr_t base, uint64_t size, const char* symbol, uintptr_t* slot) {
    if (!base || !symbol || !slot || size < 0x20) return false;

    const uint32_t mod0_offset = Read32(base + 4);
    if (!InRange(base, size, base + mod0_offset, 0x1c)) return false;
    const uintptr_t mod0 = base + mod0_offset;
    if (Read32(mod0) != kMod0Magic) return false;

    const int32_t dynamic_relative = ReadS32(mod0 + 4);
    const uintptr_t dynamic = mod0 + static_cast<intptr_t>(dynamic_relative);
    if (!InRange(base, size, dynamic, 16)) return false;

    uintptr_t symtab = 0;
    uintptr_t strtab = 0;
    uintptr_t rela = 0;
    uintptr_t jmprel = 0;
    uint64_t relasz = 0;
    uint64_t pltsz = 0;

    for (uintptr_t entry = dynamic; InRange(base, size, entry, 16); entry += 16) {
        const uint64_t tag = Read64(entry);
        const uint64_t value = Read64(entry + 8);
        if (tag == kDtNull) break;
        switch (tag) {
            case kDtSymTab: symtab = base + value; break;
            case kDtStrTab: strtab = base + value; break;
            case kDtRela: rela = base + value; break;
            case kDtRelaSz: relasz = value; break;
            case kDtJmpRel: jmprel = base + value; break;
            case kDtPltRelSz: pltsz = value; break;
            default: break;
        }
    }

    if (!symtab || !strtab || (!rela && !jmprel)) return false;
    const uintptr_t end = base + size;

    const auto search = [&](uintptr_t table, uint64_t bytes) -> bool {
        if (!table || bytes < kElf64RelaSize) return false;
        if (!InRange(base, size, table, bytes)) return false;
        const uint64_t count = bytes / kElf64RelaSize;
        for (uint64_t i = 0; i < count; ++i) {
            const uintptr_t entry = table + i * kElf64RelaSize;
            const uint64_t offset = Read64(entry);
            const uint64_t info = Read64(entry + 8);
            if ((info & 0xffffffffu) != kRAarch64JumpSlot) continue;
            const uint32_t symbol_index = static_cast<uint32_t>(info >> 32);
            const uintptr_t symbol_entry = symtab + static_cast<uint64_t>(symbol_index) * kElf64SymSize;
            if (!InRange(base, size, symbol_entry, kElf64SymSize)) continue;
            const uint32_t name_offset = Read32(symbol_entry);
            const uintptr_t name_address = strtab + name_offset;
            if (!InRange(base, size, name_address, 1)) continue;
            if (!StringEquals(reinterpret_cast<const char*>(name_address), end, symbol)) continue;
            const uintptr_t got = base + offset;
            if (!InRange(base, size, got, 8)) continue;
            *slot = got;
            return true;
        }
        return false;
    };

    if (search(jmprel, pltsz)) return true;
    return search(rela, relasz);
}

bool PatchPointer(uintptr_t address, uintptr_t value) {
    if (!address || !value || (address & 7u) != 0) return false;
    *reinterpret_cast<volatile uint64_t*>(address) = static_cast<uint64_t>(value);
    return true;
}

}  // namespace xac
