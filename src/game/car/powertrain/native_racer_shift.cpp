#if defined(__x86_64__)
#include "game/car/powertrain/engineracer.h"
#include "game/attrib/instances/default_value.h"
#include "core/hook.h"
#include <bit>
#include <cstddef>
namespace nfs::car {
namespace {
using math::Calculation;
float Read(const volatile unsigned& cell) { return std::bit_cast<float>(unsigned(cell)); }
template <class Real> float Narrow(Real value) {
    volatile float home = value;
    return home;
}
template <class Real> void Publish(volatile unsigned& cell, Real value) {
    cell = std::bit_cast<unsigned>(Narrow(value));
}
const volatile float* Sample(attrib::Array* held, unsigned index) {
    const unsigned count = held->count;
    return index < count ? reinterpret_cast<const volatile float*>(held + 1) + index
                         : static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
}
float Point(const volatile float* points, unsigned gear) { return points[gear]; }
struct __attribute__((may_alias)) ShiftTiming {
    attrib::Array entries;
    unsigned char unk_08[0x74];
    volatile float scale;
};
struct __attribute__((may_alias)) TireDimensions {
    unsigned char unk_00[0x28];
    volatile float first[2];
    volatile float third[2];
    unsigned char unk_38[8];
    volatile float second[2];
};
} // namespace
Calculation EngineRacer::ShiftDuration(const volatile unsigned& index, unsigned& reply) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const auto* held = reinterpret_cast<const ShiftTiming*>(transmissionRecord);
        const unsigned count = held->entries.count;
        const unsigned sampled = index;
        reply = count;
        auto* sample = sampled < count ? reinterpret_cast<const volatile float*>(&held->entries + 1) + sampled
                                       : static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
        return Real(held->scale) * *sample;
    });
}
Calculation EngineRacer::ShiftDurationEntry(void* self, unsigned index) {
    unsigned reply = 0;
    return static_cast<EngineRacer*>(self)->ShiftDuration(index, reply);
}
int EngineRacer::SelectGear(volatile int& input) {
    const unsigned count = gearRatios->count;
    const int index = input;
    if (unsigned(index) >= count)
        return 0;
    const int previous = selectedGear;
    if (index == previous || index < 0)
        return 0;
    math::WithPrecision([&]<class Real>() {
        Real delay = ShiftDurationEntry(this, unsigned(index));
        if (index < previous)
            delay *= Real(0.25f);
        shiftTimer = Narrow(delay);
        selectedGear = index;
        if (simulationClutch.mode == 0)
            simulationClutch.mode = 2;
    });
    return 1;
}
int EngineRacer::SelectGearEntry(void* self, int index) {
    return static_cast<EngineRacer*>(self)->SelectGear(index);
}
Calculation EngineRacer::RatioChange(EngineGearArguments& args) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        auto* firstArray = gearRatios;
        auto* first = Sample(firstArray, args.first);
        auto* secondArray = gearRatios;
        args.first = std::bit_cast<unsigned>(float(*first));
        auto* second = Sample(secondArray, args.second);
        const Real above = Read(args.first);
        const unsigned below = std::bit_cast<unsigned>(float(*second));
        const bool positive = above > Real(0);
        args.second = below;
        if (!positive || !(Real(Read(args.second)) > Real(1e-6f)))
            return Real(0);
        return Real(Read(args.first)) / Real(Read(args.second));
    });
}
Calculation EngineRacer::RatioChangeEntry(void* self, int first, int second) {
    EngineGearArguments args{unsigned(first), unsigned(second)};
    return static_cast<EngineRacer*>(self)->RatioChange(args);
}
Calculation EngineRacer::BlendGearDemand() {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        auto combine = [&](unsigned index) -> Real {
            auto* table = static_cast<const TireDimensions*>(inductionCollection.base);
            return Real(table->first[index]) * Real(0.01f) * table->second[index] * Real(0.002f) +
                   table->third[index] * Real(0.0254f);
        };
        const float lower = Narrow(combine(1) * Real(0.5f));
        const Real upper = combine(0) * Real(0.5f);
        return (upper + Real(lower)) * Real(0.5f);
    });
}
Calculation EngineRacer::GuessRPM(EngineGearArguments& args) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const Real total = BlendGearDemand();
        if (total <= Real(0))
            return rpmLimits->minimum;
        Real magnitude = Read(args.first);
        if (magnitude < Real(0))
            magnitude = -magnitude;
        const Real wideShare = magnitude / total;
        auto* heldLimits = rpmLimits;
        auto* heldRatios = gearRatios;
        const float gain = *reinterpret_cast<const volatile float*>(
            reinterpret_cast<const unsigned char*>(heldRatios) + 0x80);
        const float share = Narrow(wideShare);
        const float top = Narrow(Real(heldLimits->maximum) * Real(std::bit_cast<float>(0x3dd67750u)));
        args.first = std::bit_cast<unsigned>(top);
        const float bottom = Narrow(Real(heldLimits->minimum) * Real(std::bit_cast<float>(0x3dd67750u)));
        auto* ratio = Sample(heldRatios, args.second);
        auto* fresh = rpmLimits;
        const Real topLimit = fresh->maximum;
        args.second = std::bit_cast<unsigned>(float(fresh->minimum));
        Real blend = Real(gain) * *ratio;
        blend *= Real(share);
        const Real topAfter = Read(args.first);
        blend *= (topAfter - Real(bottom)) / topAfter;
        blend += Real(bottom);
        blend *= Real(9.549296f);
        const float rounded = Narrow(blend);
        Real answer = blend < topLimit ? Real(rounded) : topLimit;
        const Real low = Read(args.second);
        if (low > answer)
            answer = low;
        return answer;
    });
}
Calculation EngineRacer::GuessRPMEntry(void* self, unsigned speed, int gear) {
    EngineGearArguments args{speed, unsigned(gear)};
    return static_cast<EngineRacer*>(self)->GuessRPM(args);
}
int EngineRacer::MatchGear(volatile unsigned& speed) {
    if (Read(speed) < 0.0f)
        return 0;
    auto* transmission = &gearbox;
    int gear = 2, index = 2;
    if (transmission->Count() <= index)
        return gear;
    do {
        const int next = std::bit_cast<int>(unsigned(index) + 1);
        volatile float ratio = transmission->RatioChange(index, next);
        const unsigned sampled = speed;
        const Calculation guess = GuessRPMEntry(this, sampled, index);
        if (!(guess > ratio))
            break;
        gear = next;
        index = next;
    } while (index < transmission->Count());
    return gear;
}
int EngineRacer::MatchGearEntry(void* self, unsigned speed) {
    return static_cast<EngineRacer*>(self)->MatchGear(speed);
}
int EngineRacer::ShiftPotential(EngineGearArguments& args) {
    return math::WithPrecision([&]<class Real>() {
        const int gear = std::bit_cast<int>(unsigned(args.first));
        if (gear <= 1)
            return 0;
        const unsigned index = unsigned(gear);
        const float up = Point(upshiftRpm, index);
        auto* held = gearRatios;
        Publish(args.first, Real(Point(downshiftRpm, index)));
        const float spread = *Sample(held, index - 1);
        if (gear != 2 && spread > 0.0f) {
            const float previous = Point(upshiftRpm, index - 1);
            const Real ratio = GearRatioEntry(this, gear);
            const Real cap = ratio * (Real(previous) / spread) - Real(200.0f);
            const Real bottom = rpmLimits->minimum;
            Real blend = (Real(Read(args.first)) - bottom) * Real(0.65f) + bottom;
            blend = (Real(Read(args.first)) - blend) * throttle + blend;
            Publish(args.first, blend);
            const bool useBlend = blend < cap;
            Publish(args.first, useBlend ? Real(Read(args.first)) : cap);
        }
        if (Read(args.second) >= up && gear < gearbox.Count())
            return 2;
        if (Read(args.second) <= Read(args.first) && gear > 2)
            return 1;
        return 0;
    });
}
int EngineRacer::ShiftPotentialEntry(void* self, int gear, float speed) {
    EngineGearArguments args{unsigned(gear), std::bit_cast<unsigned>(speed)};
    return static_cast<EngineRacer*>(self)->ShiftPotential(args);
}
bool EngineRacer::CommitGear(EngineGearArguments& args) {
    const int count = gearbox.Count();
    const int gear = std::bit_cast<int>(unsigned(args.first));
    if (gear > count || gear < 0)
        return false;
    auto* table = gearChangeTable;
    const unsigned previous = unsigned(selectedGear);
    const unsigned ratio = table->ratioForGear(this, gear);
    if (!ratio)
        return false;
    pendingRatio = ratio;
    shiftState = 0;
    auto* driver = shiftDriver;
    if (driver->CanGrade())
        shiftEvents->Publish({ShiftEventKind::PlayerShift, driver->ownerKey, ratio,
                              static_cast<unsigned char>(unsigned(args.second)), previous, gear, 0});
    return true;
}
unsigned char EngineRacer::CommitGearEntry(void* self, int gear, unsigned how) {
    EngineGearArguments args{unsigned(gear), how};
    return static_cast<EngineRacer*>(self)->CommitGear(args);
}
void EngineRacer::DecideShift() {
    if (selectedGear == 0 || shiftTimer > 0.0f)
        return;
    auto* owner = simulationOwner;
    if (owner->Blocked() || sportShiftHold > 0.0f)
        return;
    const int gear = selectedGear;
    if (gear == 1) {
        selectedGear = 2;
        return;
    }
    if (shiftState == 1) {
        int target = std::bit_cast<int>(unsigned(gear) - 1);
        if (target > 2)
            math::WithPrecision([&]<class Real>() {
                const float rpm = Narrow(Real(wheelAngularVelocity) * Real(9.549296f));
                volatile float speed = Real(RatioChangeEntry(this, target, gear)) * rpm;
                while (ShiftPotentialEntry(this, target, speed) == 1) {
                    const int current = selectedGear;
                    --target;
                    speed = Real(RatioChangeEntry(this, target, current)) * rpm;
                    if (target <= 2)
                        break;
                }
            });
        CommitGearEntry(this, target, 1);
        return;
    }
    if (shiftState == 2 || shiftState == 4 || shiftState == 5) {
        unsigned all = 1;
        for (int wheel = 0; wheel < 4; ++wheel) {
            auto* held = wheelSet;
            unsigned below = 0;
            if (held->Grounded(wheel)) {
                auto* current = wheelSet;
                if (current->Load(wheel) < 4.0f)
                    below = 1;
            }
            all &= below;
        }
        if (all)
            CommitGearEntry(this, std::bit_cast<int>(unsigned(selectedGear) + 1), 1);
    }
}
void EngineRacer::DecideShiftEntry(void* self) { static_cast<EngineRacer*>(self)->DecideShift(); }
void EngineRacer::UpdateShiftTimers(RacerTimerArguments& args) {
    auto* source = controlSource;
    if (source && source->CanDecideShift())
        DecideShift();
    math::WithPrecision([&]<class Real>() {
        if (Real(shiftTimer) > Real(0)) {
            const Real left = Real(shiftTimer) - args.step;
            shiftTimer = left;
            if (left <= Real(0))
                shiftTimer = 0.0f;
        }
        if (!(Real(sportShiftHold) > Real(0)) || shiftState == 0)
            return;
        auto* current = controlSource;
        if (!current) {
            sportShiftHold = 0.0f;
            return;
        }
        auto* record = current->Record();
        Real drain = record->shiftTimerScale;
        drain = Real(2.0f) - drain;
        drain *= args.step;
        Real left = Real(sportShiftHold) - drain;
        if (!(left > Real(0)))
            left = Real(0);
        sportShiftHold = Narrow(left);
    });
}
void EngineRacer::UpdateShiftTimersEntry(void* self, float step) {
    RacerTimerArguments args{step};
    static_cast<EngineRacer*>(self)->UpdateShiftTimers(args);
}
bool EngineRacer::RequestSportShift(int gear) {
    if (gear == selectedGear || gear < 2 || SimulationCoupling().Coupled())
        return false;
    const int mode = gearbox.ShiftGrade();
    const int now = selectedGear;
    if ((gear > now && mode == 1) || (gear < now && mode == 2))
        return false;
    if (!CommitGearEntry(this, gear, 0))
        return false;
    sportShiftHoldBits = 0x3fa00000;
    return true;
}
bool EngineRacer::RequestSportShiftEntry(void* self, int gear) {
    return static_cast<NativeSportShiftPort*>(self)->owner->RequestSportShift(gear);
}
void EngineRacer::ChargeNitrous(volatile unsigned& amount) {
    if (!torqueListener.CanCharge())
        return;
    math::WithPrecision([&]<class Real>() {
        const Real sum = Real(Read(amount)) + nitrousCharge;
        Publish(amount, sum);
        if (!(sum < Real(1))) {
            nitrousCharge = 1.0f;
            return;
        }
        const float rounded = Read(amount);
        nitrousCharge = 0.0f > rounded ? 0.0f : rounded;
    });
}
void EngineRacer::ChargeNitrousEntry(void* face, float amount) {
    unsigned bits = std::bit_cast<unsigned>(amount);
    auto* self = reinterpret_cast<EngineRacer*>(static_cast<unsigned char*>(face) -
                                                offsetof(EngineRacer, torqueListener));
    self->ChargeNitrous(bits);
}
} // namespace nfs::car
NFS_BIND_CODE(0x00691b30, nfs::car::EngineRacer::RatioChangeEntry);
NFS_BIND_CODE(0x00691bd0, nfs::car::EngineRacer::ShiftDurationEntry);
NFS_BIND_CODE(0x00691da0, nfs::car::EngineRacer::GuessRPMEntry);
NFS_BIND_CODE(0x00691f90, nfs::car::EngineRacer::ShiftPotentialEntry);
NFS_BIND_CODE(0x006920c0, nfs::car::EngineRacer::ShiftPotentialEntry);
NFS_BIND_CODE(0x006920d0, nfs::car::EngineRacer::SelectGearEntry);
NFS_BIND_CODE(0x006a0800, nfs::car::EngineRacer::MatchGearEntry);
NFS_BIND_CODE(0x006a0aa0, nfs::car::EngineRacer::CommitGearEntry);
NFS_BIND_CODE(0x006af490, nfs::car::EngineRacer::DecideShiftEntry);
NFS_BIND_CODE(0x006af600, nfs::car::EngineRacer::RequestSportShiftEntry);
NFS_BIND_CODE(0x006af670, nfs::car::EngineRacer::UpdateShiftTimersEntry);
NFS_BIND_CODE(0x006a0470, nfs::car::EngineRacer::ChargeNitrousEntry);
#endif
