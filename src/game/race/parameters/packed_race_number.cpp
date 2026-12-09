#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/packed_race_number.h"

namespace nfs::race {
namespace {
struct ScaleCache {
    unsigned value;
    unsigned guard;

    unsigned Get(unsigned exponent) {
        if ((guard & 1u) == 0) {
            guard |= 1u;
            value = PackedRaceNumber::PowerOfTen(exponent) * 10u;
        }
        return value;
    }
    unsigned Reset() { guard &= ~1u; return guard; }
};
ScaleCache ratioScale{};
ScaleCache minimumMantissa{};
ScaleCache maximumMantissa{};
}

unsigned PackedRaceNumber::PowerOfTen(unsigned exponent) {
    if (exponent == 0) { return 1; }
    return PowerOfTen(exponent - 1u) * 10u;
}
unsigned PackedRaceNumber::RatioScale() { return ratioScale.Get(1); }
int PackedRaceNumber::MinimumMantissa() { return static_cast<int>(minimumMantissa.Get(1)); }
int PackedRaceNumber::MaximumMantissa() { return static_cast<int>(maximumMantissa.Get(2)); }
unsigned PackedRaceNumber::ResetRatioScale() { return ratioScale.Reset(); }
unsigned PackedRaceNumber::ResetMinimumMantissa() { return minimumMantissa.Reset(); }
unsigned PackedRaceNumber::ResetMaximumMantissa() { return maximumMantissa.Reset(); }

// 0x005EA390: each multiplication is rounded to float before the next test.
unsigned short PackedRaceNumber::Encode(float value) {
    return math::WithPrecision([&]<class Real>() -> unsigned short {
        const bool negative = value < 0.0f;
        if (negative) {
            volatile float rounded = static_cast<Real>(value) * Real{-1.0f};
            value = rounded;
        }
        int exponent = 0;
        int mantissa = 0;
        if (value > 0.0f) {
            while (static_cast<math::Calculation>(MinimumMantissa()) > value) {
                --exponent;
                volatile float rounded = static_cast<Real>(value) * Real{10.0f};
                value = rounded;
            }
            mantissa = ::nfs::math::IntegerConversion::ToInt32(value);
            while (mantissa >= MaximumMantissa()) {
                mantissa /= 10;
                ++exponent;
            }
        }
        // The native NEG/SHL wrap even at the invalid-conversion boundary.
        unsigned mantissaBits = static_cast<unsigned>(mantissa);
        if (negative) { mantissaBits = 0u - mantissaBits; }
        return static_cast<unsigned short>((static_cast<unsigned>(exponent) & 31u) |
                                           (mantissaBits << 5));
    });
}

// 0x005DE810: both parts are signed. Decimal scaling wraps at 32 bits
// before the signed value reaches x87; replacing it with pow changes files.
math::Calculation PackedRaceNumber::Decode(unsigned short bits) {
    const int exponent = static_cast<short>(static_cast<unsigned short>(bits << 11)) >> 11;
    unsigned power = 1;
    for (int steps = exponent < 0 ? -exponent : exponent; steps != 0; --steps) {
        power *= 10u;
    }
    const int mantissa = static_cast<short>(bits) >> 5;
    const int scale = static_cast<int>(power);
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        // FILD/FI arithmetic consumes both signed integers exactly before
        // rounding the operation to PC24. Binary64 retains all their bits.
        if (exponent < 0) {
            return static_cast<Real>(static_cast<math::Calculation>(mantissa) / scale);
        }
        return static_cast<Real>(static_cast<math::Calculation>(mantissa) * scale);
    });
}
int PackedRaceNumber::DecodeInteger(unsigned short bits) {
    return ::nfs::math::IntegerConversion::ToInt32(Decode(bits));
}
}  // namespace nfs::race
