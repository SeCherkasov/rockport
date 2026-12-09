#pragma once

#if !defined(__x86_64__)
#include "core/x87.h"
#else
#include <cmath>

namespace nfs {

// FSIN and FCOS leave finite arguments outside their reduction range in ST(0).
// For in-range arguments the native math library performs argument reduction.
inline double Sine(double angle) {
    if (std::isfinite(angle) && std::fabs(angle) >= 0x1p63) return angle;
    return std::sin(angle);
}

inline double Cosine(double angle) {
    if (std::isfinite(angle) && std::fabs(angle) >= 0x1p63) return angle;
    return std::cos(angle);
}

inline double SquareRoot(double value) {
    return std::sqrt(value);
}

inline double ArcTangent(double numerator, double denominator) {
    return std::atan2(numerator, denominator);
}

} // namespace nfs
#endif
