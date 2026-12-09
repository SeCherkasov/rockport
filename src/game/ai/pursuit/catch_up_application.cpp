#include "game/ai/pursuit/catch_up_application.h"

namespace nfs::ai {
// Consumer at 0x00429644: publish, refuse, then apply the sign-selected
// pursuit curve. Both callbacks may replace the live weight before its reload.
void ApplyCatchUp(const race::CatchUpRuntime& race, const race::CatchUpSpeed& speed,
                  const race::CatchUpTuning& tuning, volatile unsigned& flag, float& first, float& weight,
                  const volatile unsigned& parameter, const CatchUpWeightQueries& queries) {
    return math::WithPrecision([&]<class Real>() -> void {
        if (!race::ComputeCatchUp(race, speed, tuning, &first, &weight, flag)) {
            first = 0.0f;
            weight = 0.0f;
            return;
        }
        if ((flag & 0xffu) != 0u)
            return;
        bool positive;
        if (weight > 0.0f)
            positive = true;
        else if (weight < 0.0f)
            positive = false;
        else
            return;
        if (queries.alternate(queries.context) != 0) {
            const float live = static_cast<const volatile float&>(weight);
            weight = static_cast<float>(static_cast<Real>(live) * 0.5f);
        } else {
            const Real scale = queries.scale(queries.context, positive, parameter);
            const float live = static_cast<const volatile float&>(weight);
            weight = static_cast<float>(scale * live);
        }
    });
}
} // namespace nfs::ai
