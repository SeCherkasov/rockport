#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::frontend {

struct EasterEggCode {
    char text[0x20];
    std::uint32_t action;
    std::uint32_t variant;
    std::uint32_t group;
    std::uint32_t value;
    std::uint8_t active;
    std::uint8_t persistent;
    std::uint8_t enabled;
    std::uint8_t unk_33;
};
static_assert(offsetof(EasterEggCode, action) == 0x20);
static_assert(offsetof(EasterEggCode, variant) == 0x24);
static_assert(offsetof(EasterEggCode, group) == 0x28);
static_assert(offsetof(EasterEggCode, value) == 0x2c);
static_assert(offsetof(EasterEggCode, active) == 0x30);
static_assert(offsetof(EasterEggCode, persistent) == 0x31);
static_assert(offsetof(EasterEggCode, enabled) == 0x32);
static_assert(sizeof(EasterEggCode) == 0x34);

// EasterEggs, as its methods read it. Offsets are from the bodies at
// 0x00652FB0, 0x006530B0, 0x0065C210, 0x0065C2A0, 0x0065C2E0, 0x0065C410;
// `this` is the object itself in each.
struct __attribute__((may_alias)) EasterEggs {
    void* volatile dispatchTable;
    void* field_4;
    unsigned char field_8;
    unsigned char field_9;
    unsigned char pad_a[0x2];
    unsigned field_c;
    EasterEggCode* volatile codes;
    volatile unsigned codeCount;
    unsigned char pad_18[0x20];
    unsigned field_38;
    unsigned field_3c;

    static bool HasFlag(unsigned key);
};
static_assert(offsetof(EasterEggs, dispatchTable) == 0);
static_assert(offsetof(EasterEggs, field_4) == 0x4);
static_assert(offsetof(EasterEggs, field_8) == 0x8);
static_assert(offsetof(EasterEggs, field_9) == 0x9);
static_assert(offsetof(EasterEggs, field_c) == 0xc);
static_assert(offsetof(EasterEggs, codes) == 0x10);
static_assert(offsetof(EasterEggs, codeCount) == 0x14);
static_assert(offsetof(EasterEggs, field_38) == 0x38);
static_assert(offsetof(EasterEggs, field_3c) == 0x3c);
static_assert(sizeof(EasterEggs) == 0x40);

// The same operand serves the loader's ECX immediate and normal C++ callers.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern EasterEggs easterEggState;
inline constexpr auto kEasterEggStateOperand = &easterEggState;
#else
inline constexpr std::uint32_t kEasterEggStateOperand = 0x008f8408u;
#endif

inline EasterEggs* CurrentEasterEggs() {
    return reinterpret_cast<EasterEggs*>(kEasterEggStateOperand);
}

}  // namespace nfs::frontend
