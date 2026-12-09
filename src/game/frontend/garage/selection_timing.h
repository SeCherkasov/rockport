#pragma once
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include <bit>

namespace nfs::frontend {
// Signed interpretation follows the original wrapping DWORD subtraction.
// FILD retains all 32 integer bits before the PC24/53 product is rounded.
inline math::Calculation SelectionElapsed(unsigned now, unsigned then, float secondsPerTick) {
    const int elapsed = std::bit_cast<int>(now - then);
    return math::WithPrecision([&]<class Real>() {
        return math::IntegerFloatProduct<Real>(elapsed, secondsPerTick);
    });
}
struct SelectionClock {
    const volatile unsigned& now;
    const volatile float& secondsPerTick;
    const volatile float& quarter;
    const volatile float& previewDelay;
    math::Calculation Elapsed(unsigned then) const;
};
} // namespace nfs::frontend
