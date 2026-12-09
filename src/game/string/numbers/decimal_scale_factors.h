#pragma once

#include "game/string/numbers/extended_arithmetic.h"
#include <cstddef>

namespace nfs::str::numbers {

inline constexpr unsigned kDecimalScaleFactorCount = 29;

// Each array has seven nonzero digits for the first four octal places,
// then one factor for the fifth. Keep the original separator words.
struct DecimalScaleFactors {
    unsigned reservedBeforePositive;
    GuardedExtendedBinary positive[kDecimalScaleFactorCount];
    unsigned reservedBeforeReciprocal;
    GuardedExtendedBinary reciprocal[kDecimalScaleFactorCount];
};
static_assert(offsetof(DecimalScaleFactors, positive) == 0x004);
static_assert(offsetof(DecimalScaleFactors, reservedBeforeReciprocal) == 0x160);
static_assert(offsetof(DecimalScaleFactors, reciprocal) == 0x164);
static_assert(sizeof(DecimalScaleFactors) == 0x2c0);
static_assert(alignof(DecimalScaleFactors) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DecimalScaleFactors decimalScaleFactors __asm__("decimalScaleFactors");
#endif

}  // namespace nfs::str::numbers
