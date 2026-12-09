#pragma once

#include "game/math/calculation.h"

namespace nfs::math {

// i686 retains the original x87 rounding and float-remainder correction.
// Native binary64 uses truncation with the same integer result and preserves
// the original preliminary float conversion's exception effects.
class IntegerConversion final {
public:
    static long long ToInt64(Calculation value);
    static int ToInt32(Calculation value);
    static int ToInt32FromFloat(float value);
    // Interpret a stored binary32 word only after entering the conversion.
    // Movie submission relies on this ordering relative to raw field stores.
    static int ToInt32FromFloatBits(unsigned bits);
};

}  // namespace nfs::math
