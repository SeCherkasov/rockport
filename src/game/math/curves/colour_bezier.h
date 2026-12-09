#pragma once
#include "game/math/precision_arithmetic.h"

namespace nfs::math {
template<class Real> Calculation ColourBezierAt(float t, const float* shape) {
    using Wide = Calculation;
    auto R = [](Wide value) { return RoundCalculation<Real>(value); };
    const Wide u = R(1 - Wide(t));
    Wide middle = R(R(u * shape[5]) + R(Wide(t) * shape[9]));
    middle = R(R(R(middle * u) * t) * 3);
    const Wide start = R(R(R(u * u) * u) * shape[1]);
    const Wide finish = R(R(R(Wide(t) * t) * t) * shape[13]);
    return R(R(middle + start) + finish);
}
} // namespace nfs::math
