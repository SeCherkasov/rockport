#if defined(__x86_64__)
#include "game/car/powertrain/enginedragster.h"
#include "game/attrib/instances/default_value.h"
#include "game/math/scalar/interval.h"
#include "game/math/precision_arithmetic.h"
#include "core/hook.h"
#include <bit>
#include <cstddef>
namespace nfs::car {
namespace {
using math::Calculation;
float Read(const volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
template <class Real> float Narrow(Real value) {
    volatile float home = value;
    return home;
}
template <class Real> void Publish(volatile unsigned& word, Real value) {
    word = std::bit_cast<unsigned>(Narrow(value));
}
} // namespace
Calculation EngineDragster::OptimalShiftRange(volatile unsigned& original) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        auto* held = reinterpret_cast<const attrib::Array*>(transmissionRecord);
        const unsigned count = held->count;
        const unsigned index = original;
        const volatile float* sample = index < count
                                           ? reinterpret_cast<const volatile float*>(held + 1) + index
                                           : static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
        auto* current = reinterpret_cast<const DragsterShiftRangeRecord*>(transmissionRecord);
        return Real(current->width) * *sample;
    });
}
Calculation EngineDragster::OptimalShiftRangeEntry(void* self, unsigned index) {
    return static_cast<EngineDragster*>(self)->OptimalShiftRange(index);
}
Calculation EngineDragster::BoostedTorque(volatile unsigned& rpm) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const unsigned input = rpm;
        const Real base = EngineTorqueEntry(this, input);
        Publish(rpm, base);
        const Real factor = torqueFactor.Read();
        const float held = Read(rpm);
        // A subnormal F32 home still enters an x87 register with the current
        // significand precision and a wide exponent. Keep that rare product
        // in binary64 and round its significand before the real F32 store.
        const Calculation product = std::fpclassify(held) == FP_SUBNORMAL
                                        ? math::RoundCalculation<Real>(Calculation(factor) * held)
                                        : Calculation(factor * Real(held));
        Publish(rpm, product);
        if (!(torquePenalty > 0.0f) || !(product > Real(0)))
            return product;
        if (gearbox.Current() <= 2)
            return Read(rpm);
        const Real ramp = math::InverseLerp_401ae0(torquePenalty, 0.0f, 0.6f);
        const Real fraction = Real(1) - ramp * Real(0.75f);
        const float rounded = Read(rpm);
        if (std::fpclassify(rounded) == FP_SUBNORMAL)
            return math::RoundCalculation<Real>(Calculation(fraction) * rounded);
        return fraction * Real(rounded);
    });
}
Calculation EngineDragster::BoostedTorqueEntry(void* self, unsigned rpm) {
    return static_cast<EngineDragster*>(self)->BoostedTorque(rpm);
}
Calculation EngineDragster::ShiftBonus(DragsterBonusArguments& args) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        auto* driver = shiftDriver;
        if (!driver->CanGrade())
            return Real(0);
        const int from = std::bit_cast<int>(unsigned(args.from)), to = std::bit_cast<int>(unsigned(args.to));
        if (from >= to || from == 0 || to <= 1 || from <= 1 || to > gearbox.Count())
            return Real(0);
        Publish(args.from, Real(rpmTrack.Minimum()));
        const float speed = Read(args.speed), redline = Read(args.from);
        if (speed >= redline)
            return Real(-1);
        args.to = std::bit_cast<unsigned>(upshiftRpm[unsigned(from)]);
        volatile unsigned target = unsigned(to);
        const Real optimal = OptimalShiftRange(target);
        Publish(args.to, Real(Read(args.to)) - optimal);
        const float at = Read(args.speed), low = Read(args.to);
        if (!(at >= low))
            return Real(0);
        const unsigned highBits = args.from, lowBits = args.to, value = args.speed;
        const Real ramp = math::InverseLerp_401ae0(std::bit_cast<float>(value), std::bit_cast<float>(lowBits),
                                                   std::bit_cast<float>(highBits));
        return ramp * Real(-0.5f) + Real(1);
    });
}
Calculation EngineDragster::ShiftBonusEntry(void* self, unsigned speed, unsigned from, unsigned to) {
    DragsterBonusArguments args{speed, from, to};
    return static_cast<EngineDragster*>(self)->ShiftBonus(args);
}
Calculation EngineDragster::CurrentShiftBoost() {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        // The real +1B4 torque-factor entry historically subtracts 168, giving
        // a view based at the gearbox: its +174/+178 are bonus duration/strength.
        if (SimulationCoupling().Coupled() || !(bonusStrength > 0.0f))
            return Real(1);
        return Real(bonusDuration) * bonusStrength * Real(0.33333334f) + Real(1);
    });
}
Calculation EngineDragster::CurrentShiftBoostEntry(void* face) {
    auto* engine = static_cast<DragsterTorqueFactor*>(face)->owner;
    return engine->CurrentShiftBoost();
}
void EngineDragster::GrantPerfectShift() {
    math::WithPrecision([&]<class Real>() {
        const Real scaled = Real(shiftStrength.value) * Real(0.75f);
        bonusDuration = 3.0f;
        bonusStrength = Narrow(scaled);
    });
}
void EngineDragster::PostShiftEvent(bool perfect, volatile unsigned&) {
    const unsigned bits = shiftStrength.bits;
    auto* driver = shiftDriver;
    shiftEvents->Publish({perfect ? ShiftEventKind::PerfectShift : ShiftEventKind::OverRev, driver->ownerKey,
                          0, 0, 0, 0, bits});
}
int EngineDragster::ShiftGear(volatile unsigned& input) {
    const int gear = std::bit_cast<int>(unsigned(input));
    if (gear == 0)
        return 0;
    auto* control = heatControl;
    if (control->Limited()) {
        if (gear <= 0 || gear > 2)
            return 0;
        return SelectGearEntry(this, gear);
    }
    auto* driver = shiftDriver;
    if (!driver->CanGrade())
        return SelectGearEntry(this, gear);
    auto* transmission = &gearbox;
    const int previous = transmission->Current(), grade = transmission->ShiftGrade();
    bonusDuration = 0.0f;
    bonusStrength = 0.0f;
    const int shifted = SelectGearEntry(this, gear);
    if (!shifted || gear <= previous || previous <= 1)
        return shifted;
    if (grade == 4) {
        GrantPerfectShift();
        PostShiftEvent(true, input);
        return 3;
    }
    if (grade == 5) {
        PostShiftEvent(false, input);
        return 4;
    }
    return grade == 3 ? 2 : shifted;
}
int EngineDragster::ShiftGearEntry(void* self, int gear) {
    unsigned bits = unsigned(gear);
    return static_cast<EngineDragster*>(self)->ShiftGear(bits);
}
int EngineRacer::ChooseShift(EngineRacer* base, int gear, unsigned argument) {
    auto* self = static_cast<EngineDragster*>(base);
    if (!self->shiftDriver->CanGrade())
        return ShiftPotentialEntry(self, gear, std::bit_cast<float>(argument));
    volatile float reading = self->rpmTrack.Current();
    if (ShiftPotentialEntry(self, gear, reading) == 1)
        return 1;
    if (self->heatControl->Limited())
        return 0;
    int settled = 1;
    if (gear == 2) {
        for (int wheel = 0; wheel < 4; wheel++) {
            auto* held = self->shiftGradeWheels;
            int here = 0;
            if (held->Grounded(wheel)) {
                auto* current = self->shiftGradeWheels;
                if (current->Load(wheel) < 4.0f)
                    here = 1;
            }
            settled &= here;
        }
    }
    const int count = self->gearbox.Count();
    if (gear >= count || gear <= 1 || !settled)
        return 0;
    return math::WithPrecision([&]<class Real>() {
        const Real slip = EngineDragster::ShiftBonusEntry(self, std::bit_cast<unsigned>(float(reading)),
                                                          unsigned(gear), unsigned(gear + 1));
        self->shiftStrength.value = Narrow(slip);
        if (slip > Real(0))
            return 4;
        if (slip < Real(0))
            return 5;
        const float here = self->upshiftRpm[unsigned(gear)];
        const Real above =
            Real(EngineDragster::OptimalShiftRangeEntry(self, unsigned(gear + 1))) * Real(1.5f);
        return Real(here) - above < Real(reading) ? 3 : 0;
    });
}
} // namespace nfs::car
NFS_BIND_CODE(0x00692f10, nfs::car::EngineDragster::OptimalShiftRangeEntry);
NFS_BIND_CODE(0x00692f80, nfs::car::EngineDragster::BoostedTorqueEntry);
NFS_BIND_CODE(0x00693010, nfs::car::EngineDragster::ShiftBonusEntry);
NFS_BIND_CODE(0x006b3c80, nfs::car::EngineDragster::CurrentShiftBoostEntry);
NFS_BIND_CODE(0x006a0bf0, nfs::car::EngineDragster::ShiftGearEntry);
NFS_BIND_CODE(0x006a0d90, nfs::car::EngineRacer::ChooseShift);
#endif
