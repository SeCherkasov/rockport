#pragma once

#include "game/math/calculation.h"
#include <cmath>

namespace nfs::math::scalar_operations {

inline float ProductWithConstants(float left, float right, float first, float second) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(((Real(left) * right) * first) * second);
    });
}

inline float CountTimesRate(int count, float rate) {
    return WithPrecision([&]<class Real>() -> float {
        const float converted = static_cast<float>(count);
        return static_cast<float>(Real(converted) * rate);
    });
}

inline bool WithinFixedMargin(float centre, float value, float margin) {
    return WithPrecision([&]<class Real>() -> bool {
        return Real(centre) + margin >= value && Real(centre) - margin <= value;
    });
}

inline float SignedByFlags(unsigned char flags, float value, unsigned positive,
                           unsigned negative, float scale) {
    return WithPrecision([&]<class Real>() -> float {
        if ((flags & positive) != 0) return static_cast<float>(Real(value) * scale);
        if ((flags & negative) != 0) return -value;
        return 0.0f;
    });
}

inline Calculation NegatedBiasedLerp(float amount, float from, float to,
                                    float bias, float scale) {
    return WithPrecision([&]<class Real>() -> Calculation {
        const Real weight = (Real(amount) - bias) * scale;
        return -(weight * (Real(to) - from) + from);
    });
}

inline Calculation ScaleAndKeepProduct(float source, float argument,
                                       float scale, float& kept) {
    return WithPrecision([&]<class Real>() -> Calculation {
        const Real product = Real(source) * argument;
        kept = static_cast<float>(product);
        return product * scale;
    });
}

inline float ScaledPosition(float value, float origin, float span, float scale) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(((Real(value) - origin) / span) * scale);
    });
}

inline float InverseOfLine(float value, float slope, float intercept,
                           float threshold) {
    return WithPrecision([&]<class Real>() -> float {
        if (!(std::fabs(Real(slope)) <= threshold)) {
            return static_cast<float>((Real(value) - intercept) / slope);
        }
        return intercept;
    });
}

inline float BlendedRatio(float value, float argument, bool hasArgument,
                          float scale) {
    return WithPrecision([&]<class Real>() -> float {
        Real result = value;
        // The source stores the optional product in a binary32 local first.
        if (hasArgument) {
            volatile float rounded = static_cast<float>(result * (Real(argument) * scale + Real(1)));
            result = rounded;
        }
        return static_cast<float>(result + Real(1));
    });
}

}  // namespace nfs::math::scalar_operations
