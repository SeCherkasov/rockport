#include "game/car/suspension/suspension_burnout_pulse.h"
#include "game/math/curves/parameter_graph.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cmath>

namespace nfs::car {
void UpdateBurnoutPulse(SuspensionBurnoutPulse& pulse, BurnoutPulseArguments& incoming,
                        const BurnoutTuning& tuning) {
    math::WithPrecision([&]<class Real>() {
        const Real speed = incoming.speed;
        const int cycles = pulse.cycles;
        if (cycles != 0) {
            const bool steeringCancels =
                speed > Real(5) &&
                std::abs(Real(incoming.steering) * Real(0x1.921fb6p+2f)) > tuning.steeringLimit;
            if (!steeringCancels) {
                if (incoming.strength.value < tuning.strengthFloor) {
                    const Real idle = Real(incoming.elapsed) + pulse.idleTimer;
                    pulse.idleTimer = static_cast<float>(idle);
                    if (!(idle > tuning.idleLimit))
                        return;
                } else {
                    const Real left = Real(pulse.phaseTimer) - incoming.elapsed;
                    pulse.idleTimer = 0.0f;
                    pulse.phaseTimer = static_cast<float>(left);
                    if (left < 0) {
                        pulse.cycles = std::bit_cast<int>(static_cast<unsigned>(cycles) - 1u);
                        pulse.phaseTimer = std::bit_cast<float>(static_cast<unsigned>(tuning.reload));
                    }
                    return;
                }
            }
            pulse.cycles = 0;
            pulse.phaseTimer = 0.0f;
            pulse.idleTimer = 0.0f;
            pulse.amplitude = 1.0f;
            return;
        }
        if (!(speed < tuning.idleSpeed) || !(incoming.strength.value > 0.5f))
            return;
        math::EvaluateParameterGraph(&tuning.response, const_cast<float*>(&incoming.strength.value),
                                     std::bit_cast<float>(static_cast<unsigned>(incoming.strength.bits)));
        const Real sample = incoming.strength.value;
        const unsigned parity = incoming.flags & 1u;
        pulse.amplitude = static_cast<float>(sample * Real(0x1.6db6dcp-1f));
        const Real demand = Real(1.5f) - incoming.strength.value;
        incoming.strength.bits = parity;
        const auto weighted = math::IntegerCalculationProduct<Real>(tuning.cycleCount, demand);
        pulse.cycles = math::IntegerConversion::ToInt32(
            math::RoundCalculation<Real>(weighted + static_cast<int>(incoming.strength.bits)));
        pulse.phaseTimer = std::bit_cast<float>(static_cast<unsigned>(tuning.reload));
        pulse.idleTimer = 0.0f;
    });
}
} // namespace nfs::car
