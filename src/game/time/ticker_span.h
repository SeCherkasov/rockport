#pragma once
#include "game/math/precision_arithmetic.h"

namespace nfs::time {
// FILD takes a signed difference. The wrap correction rounds before FMUL.
template<class Real>
math::Calculation ScaledTickerSpan(unsigned start, unsigned end, float millisecondsPerTick) {
    const int delta = std::bit_cast<int>(end - start);
    if (delta >= 0) return math::IntegerFloatProduct<Real>(delta, millisecondsPerTick);
    const auto span = math::RoundCalculation<Real>(math::Calculation(delta) + 0x1p32);
    return math::RoundCalculation<Real>(span * millisecondsPerTick);
}
}
