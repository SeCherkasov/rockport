#if defined(__x86_64__)
#include "game/car/powertrain/enginespline.h"
#include "game/car/powertrain/engine_rpm_display.h"
#include "game/attrib/instances/default_value.h"
#include "game/math/scalar/interval.h"
#include "game/math/scalar/scalar_selection.h"
#include "core/hook.h"
#include <bit>

namespace nfs::math {
float Clamp_401d70(float, float, float);
}

namespace nfs::car {
namespace {
// Binary32 operands loaded at 8A9398 and 8A9394, respectively.
constexpr float radiansPerRpm = std::bit_cast<float>(0x3dd67750u);
constexpr float rpmPerRadian = 9.549296f;
constexpr float pi = 3.1415927f;
unsigned Bits(const volatile float& value) {
    struct __attribute__((may_alias)) Word {
        volatile unsigned bits;
    };
    return reinterpret_cast<const volatile Word*>(&value)->bits;
}
void StoreBits(volatile float& value, unsigned bits) {
    struct __attribute__((may_alias)) Word {
        volatile unsigned bits;
    };
    reinterpret_cast<volatile Word*>(&value)->bits = bits;
}
float Step(const volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
template <class Real> float Narrow(Real value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
int Next(int gear, unsigned delta) { return std::bit_cast<int>(static_cast<unsigned>(gear) + delta); }
float Ratio(const SplineDifferentialState* held, unsigned index) {
    const auto* array = &held->ratioTables.gearRatios;
    return index < array->count ? reinterpret_cast<const volatile float*>(array + 1)[index]
                                : *static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
}
template <class Real> Real Axle(AutomaticShiftWheels* held, unsigned a, unsigned b) {
    const float first = Narrow(held->table->angularVelocity(held, a));
    const Real second = held->table->angularVelocity(held, b);
    return second + first;
}
} // namespace
math::Calculation EngineSpline::GearRatio(const volatile unsigned& index) {
    SplineDifferentialState* const held = differentialState;
    return TransmissionRatioArray::Read(&held->ratioTables.gearRatios, index);
}
math::Calculation EngineSpline::GearRatioEntry(EngineSpline* self, unsigned index) {
    return self->GearRatio(index);
}
math::Calculation EngineSpline::DifferentialAngularVelocity(unsigned&) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        volatile float rear = 0.0f;
        if (differentialState->frontLoad < 1.0f)
            rear = Axle<Real>(shiftWheels, 3, 2) * Real(0.5f);
        if (differentialState->frontLoad > 0.0f) {
            const Real pair = Axle<Real>(shiftWheels, 1, 0);
            const auto* const lastRecord = differentialState;
            Real total = pair * Real(0.5f) + rear;
            if (lastRecord->frontLoad < 1.0f)
                total *= Real(0.5f);
            return total;
        }
        return rear;
    });
}
math::Calculation EngineSpline::DifferentialAngularVelocityEntry(void* self) {
    unsigned unused = 0;
    return static_cast<EngineSpline*>(self)->DifferentialAngularVelocity(unused);
}
void EngineSpline::AutoShift() {
    math::WithPrecision([&]<class Real>() {
        const int initial = selectedGear;
        if (initial == 0 || shiftHold > 0.0f)
            return;
        volatile float rpm = Real(ShiftSchedule().angularVelocity) * Real(rpmPerRadian);
        if (initial == 1) {
            selectedGear = 2;
            return;
        }
        if (!(shiftHold <= 0.0f))
            return;
        volatile float up = ShiftSchedule().Upshift(initial);
        volatile float down = ShiftSchedule().Downshift(initial);
        volatile float lower = 0.0f;
        volatile float lowRatio = GearRatioEntry(this, Next(initial, ~0u));
        const int current = selectedGear;
        if (current != 2 && lowRatio > 0.0f) {
            volatile float previous = ShiftSchedule().PreviousUpshift(current);
            const Real highRatio = GearRatioEntry(this, current);
            lower = highRatio * (Real(previous) / lowRatio) - Real(200.0f);
        }
        int heldGear = selectedGear;
        if (heldGear <= 2)
            down = ShiftSchedule().throttle < 0.2f ? Real(automaticEngineRecord->idleRpm) + Real(100.0f)
                                                   : Real(0);
        if (rpm >= up) {
            AutomaticTransmissionTable* const heldTable = transmission.table;
            heldGear = selectedGear;
            if (heldGear < heldTable->count(&transmission)) {
                unsigned all = 1;
                for (int wheel = 0; wheel < 4; ++wheel) {
                    auto* contact = shiftWheels;
                    unsigned ready = 0;
                    if (contact->Touching(wheel) != 0) {
                        auto* slip = shiftWheels;
                        if (slip->Slip(wheel) < 4.0f)
                            ready = 1;
                    }
                    all &= ready;
                }
                if (all != 0)
                    transmission.Select(Next(selectedGear, 1u));
                return;
            }
        }
        if (rpm <= down && heldGear > 1 && rpm <= lower)
            transmission.Select(Next(heldGear, ~0u));
    });
}
void EngineSpline::AutoShiftEntry(void* self) { static_cast<EngineSpline*>(self)->AutoShift(); }

math::Calculation EngineSpline::AdvanceRequestedRpm(volatile unsigned& input) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        auto* limits = rpmLimits;
        const Real range = Real(limits->redline) - limits->idle;
        if (!(requestedRpmRate > 0.000001f)) {
            StoreBits(currentRpm, Bits(requestedRpm));
        } else {
            const bool rising = currentRpm < requestedRpm;
            const Real step = range * Real(requestedRpmRate) * Real(Step(input));
            if (rising)
                currentRpm = math::Smaller(requestedRpm, Narrow(step + currentRpm));
            else
                currentRpm = math::Larger(requestedRpm, Narrow(Real(currentRpm) - step));
        }
        const unsigned heldRpm = Bits(currentRpm);
        const Real angular = Real(currentRpm) * Real(radiansPerRpm);
        selectedGear = 1;
        angularRpm = angular;
        const float high = limits->redline;
        const float low = limits->idle;
        return math::InverseLerp_401ae0(std::bit_cast<float>(heldRpm), low, high);
    });
}
float EngineSpline::SelectSimulationGear() {
    const math::Calculation angular = DifferentialAngularVelocityEntry(this);
    volatile float rounded = static_cast<float>(angular);
    bool shifted = false;
    if (angular < -pi && simulationGearbox.Current() != 0) {
        simulationGearbox.Shift(0);
        shifted = true;
    } else if (rounded > pi && simulationGearbox.Current() <= 1) {
        simulationGearbox.Shift(2);
        shifted = true;
    }
    if (!shifted)
        AutoShift();
    return rounded;
}
void EngineSpline::AdvanceSimulationTimer(volatile unsigned& input) {
    math::WithPrecision([&]<class Real>() {
        if (!(shiftHold > 0.0f)) {
            shiftHold = 0.0f;
            return;
        }
        const Real left = Real(shiftHold) - Step(input);
        shiftHold = left;
        if (left < Real(0))
            shiftHold = 0.0f;
    });
}
math::Calculation EngineSpline::AdvanceDrivenRpm(volatile unsigned& input, float angular) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        AdvanceSimulationTimer(input);
        auto* limits = rpmLimits;
        volatile float top = Real(limits->redline) * Real(radiansPerRpm);
        volatile float bottom = Real(limits->idle) * Real(radiansPerRpm);
        volatile float inertia = EngineTuning::Inertia(&engineCollection, selectedGear != 1);
        const int heldGear = selectedGear;
        const float heldDrive = differentialState->driveScale;
        const Real ratio = Real(GearRatioEntry(this, heldGear)) * heldDrive;
        const Real range = Real(top) - bottom;
        volatile float roundedRange = range;
        const Real share = range / top;
        const Real spin = angular < 0.0f ? -Real(angular) : Real(angular);
        const Real rpm = ratio * spin * share + bottom;
        volatile float roundedRpm = rpm;
        acceleratingRpm = rpm < angularRpm ? 1 : 0;
        // Clamp's three formals and selected result are binary32.
        const float clamped = math::Clamp_401d70(roundedRpm, bottom, top);
        angularRpm = clamped;
        const float target = Narrow(Real(clamped) * Real(rpmPerRadian));
        const unsigned heldCurrent = Bits(currentRpm);
        const unsigned heldStep = input;
        const int gear = simulationGearbox.Current();
        const int engaged = simulationTable->engaged(this);
        currentRpm = EngineRpmDisplay::SmoothEntry(engaged, gear, heldStep, heldCurrent,
                                                   std::bit_cast<unsigned>(target), Bits(inertia));
        const Real fraction = (Real(angularRpm) - bottom) / roundedRange;
        input = std::bit_cast<unsigned>(Narrow(fraction));
        if (!(fraction < Real(1)))
            return Real(1);
        const float value = Step(input);
        return 0.0f > value ? Real(0) : Real(value);
    });
}
bool EngineSpline::Simulate(volatile unsigned& input, SplineSimulationTail& tail) {
    if (throttleSink == nullptr || shiftWheels == nullptr)
        return false;
    const math::Calculation output =
        requestedRpmMode != 0 ? AdvanceRequestedRpm(input) : AdvanceDrivenRpm(input, SelectSimulationGear());
    SplineThrottleSink* const sink = throttleSink;
    simulationOutput = output;
    SplineThrottleSinkTable* const heldTable = sink->table;
    input = Bits(simulationOutput);
    tail.sink = sink;
    tail.table = heldTable;
    return true;
}
void EngineSpline::SimulateEntry(void* self, unsigned input) {
    SplineSimulationTail tail;
    if (static_cast<EngineSpline*>(self)->Simulate(input, tail))
        tail.table->feed(tail.sink, input);
}

void EngineSpline::ChooseStageSpeed(void* face, float argument) {
    // The native caller passes the actual torque subobject, whose owner is
    // recovered by offsetof instead of retaining the i686 +54 adjustment.
    auto* engine = reinterpret_cast<EngineSpline*>(static_cast<unsigned char*>(face) -
                                                   offsetof(EngineSpline, torqueListener));
    math::WithPrecision([&]<class Real>() {
        float total = 0.0f;
        if (engine->shiftWheels == nullptr)
            return;
        auto* samples = engine->shiftWheels;
        const unsigned count = samples->table->count(samples);
        for (unsigned index = 0; index < count; ++index) {
            auto* source = engine->shiftWheels;
            const Real one = source->table->stageSample(source, index);
            total = Narrow(one + total);
        }
        const Real wideMean = Real(total) / Real(count);
        const float mean = Narrow(wideMean);
        if (wideMean <= Real(0))
            return;
        auto* record = engine->rpmLimits;
        const float ratio = Narrow(Real(argument) / mean);
        const float first = Narrow(Real(record->redline) * Real(radiansPerRpm));
        const float second = Narrow(Real(record->idle) * Real(radiansPerRpm));
        if (argument == 0.0f) {
            engine->shiftHold = 0.0f;
            engine->selectedGear = 2;
            engine->angularRpm = Real(record->idle) * Real(radiansPerRpm);
            return;
        }
        if (argument < 0.0f) {
            engine->selectedGear = 0;
            engine->shiftHold = 0.0f;
        } else {
            engine->selectedGear = 2;
            unsigned index = 2;
            while (index < engine->differentialState->ratioTables.gearRatios.count) {
                const auto* array = engine->differentialState;
                const float value = Ratio(array, index);
                const Real scaled = Real(engine->differentialState->driveScale) * value;
                if (scaled > Real(0) && Real(first) / scaled * mean < argument)
                    engine->selectedGear = static_cast<int>(index);
                ++index;
            }
        }
        const auto* array = engine->differentialState;
        const unsigned stage = static_cast<unsigned>(engine->selectedGear);
        const float value = Ratio(array, stage);
        const Real carried = Real(engine->differentialState->driveScale) * value * Real(ratio);
        engine->angularRpm = carried * ((Real(first) - second) / first) + second;
    });
}
} // namespace nfs::car

NFS_BIND_CODE(0x006a1ac0, nfs::car::EngineSpline::SimulateEntry);
NFS_DIAGNOSTIC_CODE(0x006a1ac0, nfs::car::EngineSpline::SimulateEntry);
NFS_BIND_CODE(0x006a1740, nfs::car::EngineSpline::AutoShiftEntry);
NFS_BIND_CODE(0x006a0ef0, nfs::car::EngineSpline::GearRatioEntry);
NFS_BIND_CODE(0x006a1950, nfs::car::EngineSpline::DifferentialAngularVelocityEntry);
NFS_BIND_CODE(0x006a1560, nfs::car::EngineSpline::ChooseStageSpeed);
#endif
