#if defined(__x86_64__)
#include "game/car/powertrain/native_engine_controls.h"
#include "game/car/powertrain/native_racer.h"
#include "game/math/scalar/interval.h"
#include "game/math/scalar/scalar_selection.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/near_zero.h"
#include "core/hook.h"
#include <bit>
namespace nfs::car {
NativeNitrousSwitch nativeNitrousSwitch{};
namespace {
using math::Calculation;
template <class Real> float Narrow(Real value) {
    volatile float home = value;
    return home;
}
template<class Real> float Ramp(float value, float low, float high) {
    if constexpr (std::is_same_v<Real, float>) {
        if (std::fabs(double(value)) > 1.0e30 || std::fabs(double(low)) > 1.0e30 ||
            std::fabs(double(high)) > 1.0e30) {
            const auto span = math::RoundCalculation<Real>(double(high) - low);
            if (!(span > math::nearZeroThreshold)) return 0;
            const auto offset = math::RoundCalculation<Real>(double(value) - low);
            const float result = Narrow(math::RoundCalculation<Real>(offset / span));
            return !(result < 1.0f) ? 1.0f : (0.0f > result ? 0.0f : result);
        }
    }
    return math::InverseLerp_401ae0(value, low, high);
}
float Read(unsigned word) { return std::bit_cast<float>(word); }
const PowertrainInductionRecord* Induction(const PowertrainCollection* owner) {
    return static_cast<const PowertrainInductionRecord*>(owner->base);
}
const PowertrainNitrousRecord* Nitrous(const PowertrainCollection* owner) {
    return static_cast<const PowertrainNitrousRecord*>(owner->base);
}
struct __attribute__((may_alias)) EngineLimits {
    unsigned char unk_00[0x58];
    volatile float redline, idle;
};
} // namespace
int InductionState(const PowertrainCollection* owner) {
    auto* record = Induction(owner);
    if (!(record->high > 0.0f) && !(record->low > 0.0f))
        return 0;
    return record->crossover > 0.0f ? 1 : 2;
}
Calculation InductionCrossover(const PowertrainCollection* engine, const PowertrainCollection* induction,
                               const PowertrainNudge* nudge) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        Real t = Induction(induction)->crossover;
        if (nudge && t > Real(0)) {
            const float amount = nudge->induction;
            const Real base = !(amount < 0.0f) ? Real(1) - t : t;
            t += (base * Real(0.25f)) * amount;
        }
        auto* owner = static_cast<const EngineLimits*>(engine->base);
        const auto span = math::RoundCalculation<Real>(Calculation(owner->redline) - owner->idle);
        const auto product = math::RoundCalculation<Real>(span * t);
        return math::RoundCalculation<Real>(product + owner->idle);
    });
}
Calculation NitrousLowerEnd(const PowertrainCollection* owner, const PowertrainNudge* nudge) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        float value = Nitrous(owner)->boost;
        if (nudge)
            value = Narrow(Real(value) * (Real(nudge->nitrous) * Real(0.25f) + Real(1)));
        return Real(value) + Real(1);
    });
}
Calculation NitrousUpperEnd(const PowertrainCollection* owner, const PowertrainNudge* nudge) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const float value = Nitrous(owner)->duration;
        if (nudge)
            return Real(value) - Real(value) * nudge->nitrous * Real(0.25f);
        return value;
    });
}
Calculation EngineTuning::Boost(InductionBoostInput input) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        float* const pressure = input.pressure;
        if (pressure)
            *pressure = 0.0f;
        const float requested = Read(input.spoolBits);
        const float clamped = requested < 1.0f ? (0.0f > requested ? 0.0f : requested) : 1.0f;
        auto* engine = static_cast<const EngineLimits*>(input.engine->base);
        const float idle = engine->idle, redline = engine->redline;
        volatile float point = InductionCrossover(input.engine, input.induction, input.tunings);
        auto* record = Induction(input.induction);
        volatile float high = record->high, low = record->low;
        const float vacuum = record->vacuum;
        volatile float boost = 0.0f;
        if (high > 0.0f || low > 0.0f) {
            if (input.tunings) {
                Real adjustment = input.tunings->induction;
                Real reduction = Real(low) * adjustment;
                reduction *= Real(0.25f);
                low = Real(low) - reduction;
                adjustment *= Real(0.25f);
                adjustment += Real(1);
                high = adjustment * high;
            }
            const float rpm = Read(input.rpmBits);
            if (rpm >= point) {
                Real ratio = Ramp<Real>(rpm, point, redline);
                Real lowShare = Real(1) - ratio;
                lowShare *= Real(low);
                ratio *= Real(high);
                boost = lowShare + ratio;
                if (pressure) {
                    auto* held = Induction(input.induction);
                    low = high > low ? float(high) : float(low);
                    Real share = Ramp<Real>(boost, 0.0f, low);
                    share *= Real(held->peakPressure);
                    *pressure = share * Real(clamped);
                }
            } else if (vacuum < 0.0f) {
                const Real ratio = Ramp<Real>(rpm, idle, point);
                point = ratio;
                boost = ratio * Real(vacuum);
                if (pressure) {
                    auto* held = Induction(input.induction);
                    low = high > low ? float(high) : float(low);
                    const float negative = Narrow(-Real(boost));
                    Real share = Ramp<Real>(negative, 0.0f, low);
                    share *= Real(held->peakPressure);
                    share *= Real(point);
                    *pressure = -share;
                }
            }
        }
        return Real(clamped) * Real(boost);
    });
}
Calculation EngineTuning::InductionBoostEntry(const PowertrainCollection* engine,
                                              const PowertrainCollection* induction, float rpm, float spool,
                                              const PowertrainNudge* tuning, float* pressure) {
    return Boost(
        {engine, induction, std::bit_cast<unsigned>(rpm), std::bit_cast<unsigned>(spool), tuning, pressure});
}
void EngineRacerDoInduction(EngineRacer* engine, std::uintptr_t tuneBits, unsigned stepBits) {
    math::WithPrecision([&]<class Real>() {
        auto* nudge = reinterpret_cast<const PowertrainNudge*>(tuneBits);
        const float elapsed = Read(stepBits);
        const int state = InductionState(&engine->nosCollection);
        if (state == 0) {
            engine->inductionSpool = 0.0f;
            engine->boostFraction = 0.0f;
            engine->inductionPressure = 0.0f;
            return;
        }
        volatile float wantedSlot = math::InverseLerp_401ae0(engine->throttle, 0.0f, 0.5f);
        float wanted = wantedSlot;
        volatile float turnSlot = Real(engine->angularVelocity) * Real(9.549296f);
        const float turn = turnSlot;
        if (engine->SimulationCoupling().Coupled())
            wanted = 0.0f;
        if (state == 1 &&
            Real(InductionCrossover(&engine->engineCollection, &engine->nosCollection, nudge)) > turn)
            wanted = 0.0f;
        auto* rates = static_cast<const PowertrainInductionRecord*>(engine->inductionRecord);
        if (engine->inductionSpool > wanted) {
            const Real falling = rates->falling;
            if (falling > Real(1e-6f)) {
                const Real moved = Real(engine->inductionSpool) - Real(elapsed) / falling;
                engine->inductionSpool = moved;
                if (!(moved > Real(wanted)))
                    engine->inductionSpool = wanted;
            } else
                engine->inductionSpool = wanted;
        } else if (engine->inductionSpool < wanted) {
            const Real rising = rates->rising;
            if (rising > Real(1e-6f)) {
                const Real moved = Real(elapsed) / rising + engine->inductionSpool;
                engine->inductionSpool = moved;
                if (!(moved < Real(wanted)))
                    engine->inductionSpool = wanted;
            } else
                engine->inductionSpool = wanted;
        }
        const float held = engine->inductionSpool;
        const Real clamped = held < 1.0f ? (0.0f > held ? Real(0) : Real(held)) : Real(1);
        volatile float clampedSlot = clamped;
        const float at = clampedSlot;
        engine->inductionSpool = clamped;
        float target;
        engine->boostFraction =
            EngineTuning::Boost({&engine->engineCollection, &engine->nosCollection,
                                 std::bit_cast<unsigned>(turn), std::bit_cast<unsigned>(at), nudge, &target});
        if (engine->inductionPressure > target) {
            const Real moved = Real(engine->inductionPressure) - Real(elapsed) * Real(20);
            engine->inductionPressure = moved > Real(target) ? moved : Real(target);
        } else if (engine->inductionPressure < target) {
            const Real moved = Real(elapsed) * Real(20) + engine->inductionPressure;
            engine->inductionPressure = moved < Real(target) ? moved : Real(target);
        }
    });
}
Calculation EngineRacerDoNitrous(EngineRacer* engine, std::uintptr_t tuneBits, unsigned stepBits,
                                 unsigned wantedBits) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        auto* nudge = reinterpret_cast<const PowertrainNudge*>(tuneBits);
        const float elapsed = Read(stepBits);
        auto* port = &engine->torqueListener;
        if (!port->CanCharge())
            return Real(1);
        auto* owner = engine->simulationOwner;
        volatile float speedSlot = Real(owner->table->speed(owner)) * Real(2.23699f);
        float rate = 0.0f;
        const float speed = speedSlot;
        auto* source = engine->heatDriver;
        auto* holder = source->Subject();
        using Flag = unsigned char (*)(DragsterHeatSubject*);
        const bool recharge =
            !holder || reinterpret_cast<Flag>(reinterpret_cast<void* const*>(holder->table)[17])(holder);
        bool armed = false;
        do {
            if (recharge) {
                auto* curve = static_cast<const PowertrainNitrousRecord*>(engine->nosRecord);
                const float mark = curve->rampStart;
                if (speed >= mark) {
                    if (engine->selectedGear < 2)
                        break;
                    rate = curve->slowRate;
                    const float ramp = math::InverseLerp_401ae0(speed, mark, curve->rampEnd);
                    rate = Narrow((Real(curve->fastRate) - rate) * ramp + rate);
                }
            }
            if (engine->selectedGear < 2 || !(engine->throttle > 0.0f) || engine->wobbleListener.Blocked())
                break;
            armed = (wantedBits & 0xffu) != 0;
        } while (false);
        using Mark = unsigned char (*)(RacerChargePort*);
        auto slow = [&] {
            return reinterpret_cast<Mark>(reinterpret_cast<void* const*>(port->table)[8])(port);
        };
        if (speed < 10.0f && !slow())
            armed = false;
        else if (speed < 5.0f && slow())
            armed = false;
        volatile float spanSlot = NitrousUpperEnd(&engine->tireCollection, nudge);
        const float span = spanSlot;
        if (!(span > 0.0f)) {
            engine->nitrousCharge = 0.0f;
            engine->nitrousRecovery = 0.0f;
            return Real(1);
        }
        const float back = static_cast<const PowertrainNitrousRecord*>(engine->nosRecord)->recovery;
        if (armed && engine->nitrousCharge > 0.0f) {
            volatile float spentSlot = Real(elapsed) / Real(span);
            float spent = spentSlot;
            using Kind = int (*)(RacerSimulationOwner*);
            if (nativeNitrousSwitch.disabled ||
                reinterpret_cast<Kind>(reinterpret_cast<void* const*>(owner->table)[22])(owner) == 6)
                spent = 0.0f;
            auto* modifier = engine->torqueBoost;
            if (modifier) {
                volatile float scaled = (Real(modifier->Factor()) * Real(-0.5f) + Real(1)) * Real(spent);
                spent = scaled;
            }
            engine->nitrousCharge = Real(engine->nitrousCharge) - Real(spent);
            volatile float answer = NitrousLowerEnd(&engine->tireCollection, nudge);
            engine->nitrousRecovery = 1.0f;
            const float left = engine->nitrousCharge;
            engine->nitrousCharge = left > 0.0f ? left : 0.0f;
            return float(answer);
        }
        if (engine->nitrousRecovery > 0.0f && back > 0.0f) {
            const Real moved = Real(engine->nitrousRecovery) - Real(elapsed) / Real(back);
            engine->nitrousRecovery = moved;
            if (!(moved > Real(0)))
                engine->nitrousRecovery = 0.0f;
            return Real(1);
        }
        if (engine->nitrousCharge < 1.0f && rate > 0.0f) {
            const Real quotient = Real(elapsed) / Real(rate);
            volatile float stored = quotient;
            auto* modifier = engine->torqueBoost;
            const Real gain = modifier ? (Real(modifier->Factor()) + Real(1)) * Real(stored) : quotient;
            engine->nitrousCharge = math::Smaller(Narrow(gain + engine->nitrousCharge), 1.0f);
        }
        engine->nitrousRecovery = 0.0f;
        return Real(1);
    });
}
} // namespace nfs::car
NFS_BIND_CODE(0x0066bcc0, nfs::car::EngineTuning::InductionBoostEntry);
NFS_BIND_CODE(0x00692c50, nfs::car::EngineRacerDoInduction);
NFS_BIND_CODE(0x00692930, nfs::car::EngineRacerDoNitrous);
#endif
