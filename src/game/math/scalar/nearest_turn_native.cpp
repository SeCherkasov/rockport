#if defined(__x86_64__)
#include "game/math/scalar/nearest_turn.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include <cmath>
#include <emmintrin.h>
namespace nfs::math {
float NearestTurn(float reference, float angle) {
    return WithPrecision([&]<class Real>() {
        // 890960 is the read-only binary32 degree turn 360.0. Only 'here'
        // stays wide; all other distances and both alternatives cross F32.
        const Calculation here = std::fabs(RoundCalculation<Real>(Calculation(reference) - angle));
        const float ahead = StoreCalculation32(RoundCalculation<Real>(Calculation(angle) + 360.0f));
        const float toAhead = StoreCalculation32(std::fabs(RoundCalculation<Real>(Calculation(reference) - ahead)));
        const float behind = StoreCalculation32(RoundCalculation<Real>(Calculation(angle) - 360.0f));
        const float toBehind = StoreCalculation32(std::fabs(RoundCalculation<Real>(Calculation(reference) - behind)));
        if (toAhead < here && toAhead < toBehind) return ahead;
        if (toBehind < here && toBehind < toAhead) return behind;
        // The original's final FLD/FSTP quiets a signalling argument too.
        return _mm_cvtss_f32(_mm_cvtsd_ss(_mm_setzero_ps(),
            _mm_cvtss_sd(_mm_setzero_pd(), _mm_set_ss(angle))));
    });
}
}
#endif
