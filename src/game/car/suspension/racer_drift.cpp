#include "game/car/suspension/racer_drift.h"
#include "game/car/suspension/chassis_state.h"
#include "game/math/vectors/vector_operations.h"
#include "game/math/precision_arithmetic.h"
#include <cmath>

namespace nfs::car {
namespace {
float Magnitude(float value) { return value < 0.0f ? -value : value; }
} // namespace
void UpdateRacerDrift(const RacerDriftView& drift, const ChassisState& state) {
    math::WithPrecision([&]<class Real>() {
        using Wide = math::Calculation;
        const auto rounded = [](Wide value) { return math::RoundCalculation<Real>(value); };
        constexpr float minimumHeading = 0x1.111112p-5f;
        constexpr float minimumSpeed = 0x1.ad2618p+3f;
        const int initial = drift.mode;
        if (initial != 0 && ((state.controlFlags & 1u) || state.chassisCode == 1)) {
            drift.mode = 0;
            drift.fraction = 0;
            return;
        }
        const Real rate = initial == 0 || initial == 3   ? Real(-2)
                          : initial == 1 || initial == 2 ? Real(8)
                                                         : Real(0);
        const Wide fraction = rounded(rounded(Wide(rate) * state.step.value) + drift.fraction);
        drift.fraction = static_cast<float>(fraction);
        if (fraction <= Real(0)) {
            drift.mode = 0;
            drift.fraction = 0;
        } else if (fraction >= Real(1)) {
            drift.mode = 2;
            drift.fraction = 1;
        }

        if (drift.mode > 1) {
            const Wide direction = rounded(Wide(state.dampingAxisY.value[1]) * state.heading.value);
            const float steering = drift.averagedSteering;
            bool holding = direction < 0 && Magnitude(state.heading.value) <= 0.25f &&
                           state.speed.value > minimumSpeed &&
                           rounded(Wide(steering) * state.heading.value) <= 0 &&
                           Magnitude(state.heading.value) > minimumHeading;
            if (!holding) {
                const Wide drive =
                    rounded(rounded(Wide(state.steering.value) * state.heading.value) * state.throttle.value);
                holding = drive > minimumHeading && state.speed.value > minimumSpeed;
            }
            if (holding)
                drift.mode = 2;
            else
                drift.mode =
                    rounded(Wide(Magnitude(state.heading.value)) * state.throttle.value) > minimumHeading ? 1
                                                                                                          : 3;
        } else if (state.speed.value > minimumSpeed &&
                   (state.stopInput.value > 0.5f || Magnitude(state.heading.value) > minimumHeading)) {
            drift.mode = 1;
        }
        if (drift.fraction <= 0)
            return;
        const float yaw = state.dampingAxisY.value[1];
        const float slip = math::StoreCalculation32(rounded(Wide(state.heading.value) * 0x1.921fb6p+2f));
        if (drift.charge <= 0 && state.speed.value > 15.64605f && Magnitude(slip) > 0.52358997f) {
            if (void* player = drift.player(drift.owner)) {
                drift.chargeGameBreaker(
                    player, math::StoreCalculation32(
                                rounded(rounded(Wide(drift.fraction) * state.step.value) * 0.5f)));
            }
        }
        if (rounded(Wide(yaw) * slip) < 0 && drift.groundedWheels >= 2u) {
            math::EvaluateParameterGraph(&drift.damping, &drift.dampingScratch, Magnitude(slip));
            // PC24 rounds each significand while retaining the x87 exponent
            // range. Large early factors can become finite again at yaw.
            math::Calculation coefficient = math::RoundCalculation<Real>(
                math::Calculation(state.actuatorVector.value[1]) * drift.fraction);
            coefficient = math::RoundCalculation<Real>(coefficient * drift.dampingScratch);
            coefficient = math::RoundCalculation<Real>(coefficient * yaw);
            const float factor = math::StoreCalculation32(math::RoundCalculation<Real>(coefficient * -4.0f));
            float moment[3];
            math::Scale3(reinterpret_cast<const float*>(state.matrix + 0x10), factor, moment);
            drift.applyTorque(drift.owner, moment);
        }

        const Wide counter =
            rounded(Wide(slip) * state.steering.value) > 0 ? Wide(Magnitude(state.steering.value)) : Wide(0);
        const Wide angle = rounded(Wide(Magnitude(yaw)) + Magnitude(slip));
        const Wide mixed = rounded(rounded(angle * 0.5f) + rounded(counter * 4.0f));
        const float key = math::StoreCalculation32(rounded(mixed * drift.fraction));
        const auto friction = drift.friction.Sample(key);
        for (unsigned i = 2; i != 4; ++i) {
            auto* wheel = static_cast<unsigned char*>(drift.wheels[i]);
            *reinterpret_cast<volatile float*>(wheel + 0x12c) = static_cast<float>(friction);
        }
    });
}
} // namespace nfs::car
