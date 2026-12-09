#pragma once

#include <cstddef>

namespace nfs::str {

struct SmallDecimalText {
    float unk_00;
    char three[4];
    char two[4];
    char one[4];
};

static_assert(sizeof(SmallDecimalText) == 0x10);
static_assert(offsetof(SmallDecimalText, three) == 0x04);
static_assert(offsetof(SmallDecimalText, two) == 0x08);
static_assert(offsetof(SmallDecimalText, one) == 0x0C);

extern const SmallDecimalText string_small_decimal_text __asm__("string_small_decimal_text");

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
inline const auto* const kSmallDecimalText =
    reinterpret_cast<const SmallDecimalText*>(0x008A04F0u);
#else
inline constexpr const auto* kSmallDecimalText = &string_small_decimal_text;
#endif

}  // namespace nfs::str
