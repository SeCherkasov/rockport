#include "game/ai/vehicles/pedal_control.h"
#include <bit>
namespace nfs::ai {
namespace {
float Float(unsigned bits) { return std::bit_cast<float>(bits); }
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
float Clamp(float value, float low, float high) {
    const float larger = value > low ? value : low;
    return high < larger ? high : larger;
}
template <class Real> struct PedalKernel {
    static float Store(Real value) {
        volatile float home = static_cast<float>(value);
        return home;
    }
    static void Accumulate(PidError& pid, unsigned error, volatile unsigned& demand,
                           const PidPedalTuning& tuning) {
        const float integral = Store(Real(pid.Integral()));
        const float boundedIntegral = Clamp(integral, -5, 5);
        const float derivative = pid.derivativeHistory.mean;
        const float integralTerm = Store(Real(boundedIntegral) * Real(tuning.integral));
        const float boundedDerivative = Clamp(derivative, -10, 10);
        const Real historyTerm = Real(boundedDerivative) * Real(tuning.derivative) + Real(integralTerm);
        const Real errorTerm = Real(Float(error)) * Real(tuning.error);
        demand = Bits(Store(errorTerm + historyTerm + Real(Float(demand))));
    }
    static void Publish(void* controls, volatile unsigned& step, const PidPedalState& s,
                        const PidPedalSource& source) {
        const unsigned requested = s.demand;
        const unsigned target = s.target;
        step = requested;
        const float demand = Float(step);
        s.previousTarget = target;
        if (!(demand < 1))
            step = Bits(1);
        else if (-1 > Float(step))
            step = Bits(-1);
        else
            step = Bits(Store(Real(Float(step))));
        const unsigned bounded = step;
        const bool positive = Float(step) > 0;
        s.demand = bounded;
        if (!positive)
            step = 0;
        else
            step = 1 < Float(step) ? Bits(1) : Bits(Store(Real(Float(step))));
        const unsigned gas = step;
        source.gas(controls, gas);
        // Gas may replace the live demand. Capture the terminal brake slot
        // before the last publication to the borrowed incoming scratch word.
        const Real negative = -Real(Float(s.demand));
        step = Bits(Store(negative));
        Real brake;
        if (!(negative > 0))
            brake = 0;
        else
            brake = Real(Float(step));
        if (brake > 0 && Real(1) < Real(Float(step))) {
            const VehicleControlTail call = source.captureBrake(controls);
            step = Bits(1);
            (*call.slot)(call.receiver, step);
        } else {
            const VehicleControlTail call = source.captureBrake(controls);
            step = Bits(Store(brake));
            (*call.slot)(call.receiver, step);
        }
    }
    static void Update(volatile unsigned& step, const PidPedalState& s, const PidPedalSource& source,
                       const PidPedalTuning& tuning) {
        if (!(source.channels(source.context) & 2))
            return;
        void* const controls = source.controls(source.context);
        if (!controls)
            return;
        source.gas(controls, 0);
        source.brake(controls, 0);
        source.handbrake(controls, 0);
        source.auxiliary(controls, 0);
        if (source.airborne(source.context))
            s.demand = 0x3f4ccccdu;
        else if (!s.reverseSelection && s.turning) {
            s.demand = Bits(1);
            source.handbrake(controls, Bits(1));
        } else {
            const bool reversing = source.reversing(source.context);
            const float speed = Store(Real(source.speed(source.context)));
            const float target = Float(s.target);
            const unsigned elapsed = step;
            PidError* const pid = source.error(source.context);
            const unsigned error = Bits(Store(Real(speed) - Real(target)));
            pid->Record(error, elapsed, 0, 0);
            if (target < 0.5f)
                s.demand = Bits(-1);
            else if (reversing)
                s.demand = speed > 1 ? Bits(-1) : Bits(1);
            else if (speed < -1)
                s.demand = Bits(-1);
            else
                Accumulate(*source.error(source.context), error, s.demand, tuning);
        }
        Publish(controls, step, s, source);
    }
};
} // namespace
void AccumulatePidPedalDemand(PidError& error, unsigned sample, volatile unsigned& demand,
                              const PidPedalTuning& tuning) {
    math::WithPrecision([&]<class Real> { PedalKernel<Real>::Accumulate(error, sample, demand, tuning); });
}
void PublishPidPedals(void* controls, volatile unsigned& step, const PidPedalState& state,
                      const PidPedalSource& source) {
    math::WithPrecision([&]<class Real> { PedalKernel<Real>::Publish(controls, step, state, source); });
}
void UpdatePidPedals(volatile unsigned& step, const PidPedalState& state, const PidPedalSource& source,
                     const PidPedalTuning& tuning) {
    math::WithPrecision([&]<class Real> { PedalKernel<Real>::Update(step, state, source, tuning); });
}
} // namespace nfs::ai
