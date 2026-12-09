#pragma once
#include "game/math/calculation.h"
#include "game/math/native_exponent.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <type_traits>
namespace nfs::math {
template <class Real> Calculation RoundCalculation(Calculation value) {
#if defined(__x86_64__)
    if constexpr (std::is_same_v<Real, float>) {
        // PC24 rounds the significand without narrowing intermediate exponents.
        if (std::isfinite(value) && value != 0) {
            if (std::fabs(value) >= 0x1p-126 && std::fabs(value) <= 0x1.fffffep127) {
                volatile float rounded = static_cast<float>(value);
                return rounded;
            }
            int exponent;
            const double fraction = NativeFrexp(value, &exponent);
            volatile float rounded = static_cast<float>(fraction);
            return NativeLdexp(static_cast<double>(rounded), exponent);
        }
        return static_cast<float>(value);
    }
#endif
    return value;
}
template <class Real> Calculation IntegerFloatProduct(int value, float factor) {
#if defined(__x86_64__)
    const unsigned bits = std::bit_cast<unsigned>(factor);
    const unsigned exponent = (bits >> 23) & 255u;
    if (exponent != 255u) {
        const unsigned significand = (bits & 0x7fffffu) | (exponent ? 0x800000u : 0u);
        std::int64_t product = std::int64_t(value) * significand;
        if (bits >> 31)
            product = -product;
        // FILD retains all 32 bits. Round the exact 55-bit integer product
        // once, then apply an exact power of two; double then float can tie.
        Calculation rounded;
        if constexpr (std::is_same_v<Real, float>) {
            volatile float stored = static_cast<float>(product);
            rounded = stored;
        } else
            rounded = static_cast<double>(product);
        if (product == 0 && ((bits >> 31) ^ (value < 0)))
            rounded = -0.0;
        return NativeLdexp(rounded, exponent ? int(exponent) - 150 : -149);
    }
#endif
    return RoundCalculation<Real>(Calculation(value) * Calculation(factor));
}
template <class Real> Calculation IntegerCalculationProduct(int value, Calculation factor) {
#if defined(__x86_64__)
    if constexpr (std::is_same_v<Real, float>) {
        if (std::isfinite(factor) && factor != 0) {
            int exponent;
            const float fraction = static_cast<float>(NativeFrexp(factor, &exponent));
            return NativeLdexp(IntegerFloatProduct<Real>(value, fraction), exponent);
        }
    }
#endif
    return RoundCalculation<Real>(Calculation(value) * factor);
}
inline float StoreCalculation32(Calculation value) {
    volatile float result = static_cast<float>(value);
    return result;
}
} // namespace nfs::math
