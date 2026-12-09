#pragma once

#include "game/math/calculation.h"

namespace nfs::race {

// Race files use a signed eleven-bit mantissa and signed five-bit decimal
// exponent. Arithmetic remains wide until the format requires float rounding.
class PackedRaceNumber final {
public:
    static unsigned short Encode(float value);
    static math::Calculation Decode(unsigned short bits);
    static int DecodeInteger(unsigned short bits);
    static unsigned PowerOfTen(unsigned exponent);
    static unsigned RatioScale();
    static int MinimumMantissa();
    static int MaximumMantissa();
    static unsigned ResetRatioScale();
    static unsigned ResetMinimumMantissa();
    static unsigned ResetMaximumMantissa();
};

}  // namespace nfs::race
