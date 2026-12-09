#include "game/math/native_exponent.h"
#include "game/race/racers/racer_info.h"
#include "game/sim/clock.h"

#if defined(__x86_64__)
#include <cmath>
#include <type_traits>
#endif

namespace nfs::race {
// 0x005E3390: the quotient consumes the wide elapsed timer value.
math::Calculation RacerInfo::AverageSpeed() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const math::Calculation elapsed = raceTimer.Elapsed();
        if (elapsed > 0.0f) {
#if defined(__x86_64__)
            if constexpr (std::is_same_v<Real, float>) {
                // PC24 rounds the significand without binary32 exponent limits.
                // Normalize the ratio before its one ordinary float division.
                if (std::isfinite(distanceTravelled) && std::isfinite(elapsed) &&
                    distanceTravelled != 0.0f) {
                    int numeratorExponent, denominatorExponent;
                    const float numerator = ::nfs::math::NativeFrexp(distanceTravelled, &numeratorExponent);
                    const float denominator = static_cast<float>(::nfs::math::NativeFrexp(elapsed, &denominatorExponent));
                    const float quotient = numerator / denominator;
                    return ::nfs::math::NativeLdexp(static_cast<double>(quotient),
                                      numeratorExponent - denominatorExponent);
                }
            }
#endif
            return static_cast<Real>(distanceTravelled / elapsed);
        }
        return 0.0f;
    });
}
} // namespace nfs::race
