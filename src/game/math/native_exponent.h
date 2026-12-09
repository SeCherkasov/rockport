#pragma once
#include <bit>
#include <cmath>
#include <cstdint>

namespace nfs::math {
#if defined(__x86_64__)
// A native binary exponent split. Normalizing a subnormal by an exact power
// of two avoids the MinGW frexp/scalbn implementations' hidden x87 path.
inline double NativeFrexp(double value, int* exponent) {
    auto bits = std::bit_cast<std::uint64_t>(value);
    int field = int((bits >> 52) & 0x7ffu);
    if (field == 0) {
        if ((bits << 1) == 0) { *exponent = 0; return value; }
        value *= 0x1p54;
        bits = std::bit_cast<std::uint64_t>(value);
        field = int((bits >> 52) & 0x7ffu) - 54;
    } else if (field == 0x7ff) {
        *exponent = 0;
#if defined(_WIN32)
        // The existing Windows double frexp preserves even a signalling NaN.
        return value;
#else
        return value + value;
#endif
    }
    *exponent = field - 1022;
    return std::bit_cast<double>((bits & 0x800fffffffffffffull) | 0x3fe0000000000000ull);
}
inline float NativeFrexp(float value, int* exponent) {
    unsigned bits = std::bit_cast<unsigned>(value);
    int field = int((bits >> 23) & 0xffu);
    if (field == 0) {
        if ((bits << 1) == 0) { *exponent = 0; return value; }
        value *= 0x1p25f;
        bits = std::bit_cast<unsigned>(value);
        field = int((bits >> 23) & 0xffu) - 25;
    } else if (field == 0xff) {
        *exponent = 0;
        return value + value;
    }
    *exponent = field - 126;
    return std::bit_cast<float>((bits & 0x807fffffu) | 0x3f000000u);
}
// Keep the final subnormal/overflow rounding in one native multiplication.
// Large exponents use exact normal factors first; the exponent argument is
// bounded before constructing the final power of two, including INT_MIN/MAX.
inline double NativeScalbn(double value, int exponent) {
    if (exponent > 1023) {
        value *= 0x1p1023;
        exponent -= 1023;
        if (exponent > 1023) {
            value *= 0x1p1023;
            exponent -= 1023;
            if (exponent > 1023) exponent = 1023;
        }
    } else if (exponent < -1022) {
        value *= 0x1p-969;
        exponent += 969;
        if (exponent < -1022) {
            value *= 0x1p-969;
            exponent += 969;
            if (exponent < -1022) exponent = -1022;
        }
    }
    const double factor = std::bit_cast<double>(std::uint64_t(exponent + 1023) << 52);
    return value * factor;
}
inline float NativeScalbn(float value, int exponent) {
    if (exponent > 127) {
        value *= 0x1p127f;
        exponent -= 127;
        if (exponent > 127) {
            value *= 0x1p127f;
            exponent -= 127;
            if (exponent > 127) exponent = 127;
        }
    } else if (exponent < -126) {
        value *= 0x1p-102f;
        exponent += 102;
        if (exponent < -126) {
            value *= 0x1p-102f;
            exponent += 102;
            if (exponent < -126) exponent = -126;
        }
    }
    const float factor = std::bit_cast<float>(unsigned(exponent + 127) << 23);
    return value * factor;
}
inline double NativeLdexp(double value, int exponent) {
#if defined(_WIN32)
    if ((std::bit_cast<std::uint64_t>(value) & 0x7ff0000000000000ull) == 0x7ff0000000000000ull)
        return value;
#endif
    return NativeScalbn(value, exponent);
}
inline float NativeLdexp(float value, int exponent) { return NativeScalbn(value, exponent); }
#else
// The existing i686 runtime retains its original library and x87 behavior.
inline double NativeFrexp(double value, int* exponent) { return std::frexp(value, exponent); }
inline float NativeFrexp(float value, int* exponent) { return std::frexp(value, exponent); }
inline long double NativeFrexp(long double value, int* exponent) { return std::frexp(value, exponent); }
inline double NativeScalbn(double value, int exponent) { return std::scalbn(value, exponent); }
inline float NativeScalbn(float value, int exponent) { return std::scalbn(value, exponent); }
inline long double NativeScalbn(long double value, int exponent) { return std::scalbn(value, exponent); }
inline double NativeLdexp(double value, int exponent) { return std::ldexp(value, exponent); }
inline float NativeLdexp(float value, int exponent) { return std::ldexp(value, exponent); }
inline long double NativeLdexp(long double value, int exponent) { return std::ldexp(value, exponent); }
#endif
} // namespace nfs::math
