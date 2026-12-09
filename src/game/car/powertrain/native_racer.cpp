#if defined(__x86_64__)
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/native_braking.h"
#include "game/attrib/instances/default_value.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include "core/hook.h"
#include <bit>
#include <cmath>
#include <limits>

namespace nfs::math {
float Clamp_401d70(float, float, float);
}
namespace nfs::car {
namespace {
using math::Calculation;
float Read(const volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
template <class Real> float Narrow(Real value) {
    volatile float rounded = value;
    return rounded;
}
template <class Real> void Publish(volatile unsigned& word, Real value) {
    word = std::bit_cast<unsigned>(Narrow(value));
}
const volatile float* Sample(attrib::Array* held, unsigned index) {
    const unsigned count = held->count;
    return index < count ? reinterpret_cast<const volatile float*>(held + 1) + index
                         : static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
}
template <class Real> Real Axle(RacerWheelSet* held, int first, int second, bool slip) {
    volatile float stored = slip ? held->table->load(held, first) : held->table->angularVelocity(held, first);
    const Real other = slip ? held->table->load(held, second) : held->table->angularVelocity(held, second);
    return other + stored;
}
} // namespace
Calculation EngineRacer::ReadThrottle() {
    if (wobbleListener.Blocked() == 0) {
        auto* input = controlSource;
        if (input != nullptr) {
            const auto* record = reinterpret_cast<const RacerThrottleRecord*>(input->Record());
            return record->throttle;
        }
    }
    return 0.0;
}
Calculation EngineRacer::ReadThrottleEntry(void* self) {
    return static_cast<EngineRacer*>(self)->ReadThrottle();
}
Calculation EngineRacer::EngineTorque(volatile unsigned& originalRpm) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const unsigned rpm = originalRpm;
        const Calculation wideTorque = EngineTuning::Torque(&engineCollection, std::bit_cast<float>(rpm));
        auto* owner = reinterpret_cast<RacerTorqueModeSource*>(simulationOwner);
        auto* heldTable = owner->table;
        if (wideTorque != 0.0 && std::fabs(wideTorque) < double(std::numeric_limits<float>::min())) {
            const auto scaled = math::RoundCalculation<Real>(wideTorque * double(1.3558f));
            const Real boost = Real(boostFraction) + Real(1);
            Publish(originalRpm, math::RoundCalculation<Real>(Calculation(boost) * scaled));
            if (heldTable->mode(owner) == 6)
                return Read(originalRpm);
            return math::RoundCalculation<Real>(Calculation(Read(originalRpm)) * float(nitrousFactor));
        }
        const Real torque = wideTorque;
        const Real scaled = torque * Real(1.3558f);
        const Real boost = Real(boostFraction) + Real(1);
        Publish(originalRpm, boost * scaled);
        if (heldTable->mode(owner) == 6)
            return Read(originalRpm);
        return Real(Read(originalRpm)) * Real(nitrousFactor);
    });
}
Calculation EngineRacer::EngineTorqueEntry(void* self, unsigned rpm) {
    return static_cast<EngineRacer*>(self)->EngineTorque(rpm);
}
Calculation EngineRacer::GearRatio(const volatile unsigned& index) {
    auto* held = transmissionRecord;
    return TransmissionRatioArray::Read(&held->ratioTables.gearRatios, index);
}
Calculation EngineRacer::GearTorqueScale(const volatile unsigned& index) {
    auto* held = transmissionRecord;
    return TransmissionRatioArray::Read(&held->ratioTables.torqueScales, index);
}
Calculation EngineRacer::GearRatioEntry(EngineRacer* self, unsigned index) { return self->GearRatio(index); }
Calculation EngineRacer::GearTorqueScaleEntry(EngineRacer* self, unsigned index) {
    return self->GearTorqueScale(index);
}
unsigned EngineRacer::HasFrontDrivenAxle() { return transmissionRecord->frontLoad > 0.0f; }
unsigned EngineRacer::HasRearDrivenAxle() { return transmissionRecord->frontLoad < 1.0f; }
Calculation EngineRacer::DifferentialAngularVelocity(const volatile unsigned char& clamped) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const bool floored = gearbox.Current() == 0;
        volatile float front = 0.0f;
        if (transmissionRecord->frontLoad > 0.0f) {
            const Real pair = Axle<Real>(wheelSet, 1, 0, false);
            const unsigned char clamp = clamped;
            const Real sum = pair * Real(0.5f);
            if (clamp != 0)
                front = floored ? (sum < Real(0) ? sum : Real(0)) : (sum > Real(0) ? sum : Real(0));
            else if (std::fabs(sum) > Real(0))
                front = sum;
        }
        if (transmissionRecord->frontLoad < 1.0f) {
            const Real pair = Axle<Real>(wheelSet, 3, 2, false);
            const unsigned char clamp = clamped;
            const Real rear = pair * Real(0.5f);
            if (clamp != 0)
                return floored ? (rear < front ? rear : Real(front)) : (rear > front ? rear : Real(front));
            return std::fabs(rear) > std::fabs(Real(front)) ? rear : Real(front);
        }
        return front;
    });
}
Calculation EngineRacer::DifferentialAngularVelocityEntry(EngineRacer* self, unsigned clamp) {
    const unsigned char byte = clamp;
    return self->DifferentialAngularVelocity(byte);
}
Calculation EngineRacer::DriveWheelSlippage(unsigned&) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        volatile float rear = 0.0f;
        volatile int counted = 0;
        if (transmissionRecord->frontLoad < 1.0f) {
            counted = 2;
            rear = Axle<Real>(wheelSet, 2, 3, true);
        }
        if (transmissionRecord->frontLoad > 0.0f) {
            counted = counted + 2;
            const Real front = Axle<Real>(wheelSet, 1, 0, true);
            return (front + rear) / Real(counted);
        }
        return Real(rear) / Real(counted);
    });
}
Calculation EngineRacer::DriveWheelSlippageEntry(void* self) {
    unsigned unused = 0;
    return static_cast<EngineRacer*>(self)->DriveWheelSlippage(unused);
}
Calculation EngineRacer::BrakingTorque(RacerBrakeArguments& incoming) {
    return detail::BrakeTorque([&] { return reinterpret_cast<detail::BrakeRecord*>(rpmLimits); }, incoming);
}

Calculation EngineRacer::BrakingTorqueEntry(EngineRacer* self, unsigned scale, unsigned at) {
    RacerBrakeArguments incoming{scale, at};
    return self->BrakingTorque(incoming);
}
namespace {
template <class Real>
void DistributeAxle(EngineRacer& engine, unsigned first, bool locked, volatile unsigned& base) {
    auto* wheels = engine.wheelSet;
    if (wheels->Grounded(first) == 0) {
        wheels = engine.wheelSet;
        if (wheels->Grounded(first + 1u) == 0)
            locked = true;
    }
    wheels = engine.wheelSet;
    volatile float firstSpeed = wheels->table->angularVelocity(wheels, first);
    wheels = engine.wheelSet;
    volatile float secondSpeed = wheels->table->angularVelocity(wheels, first + 1u);
    Real firstWide;
    if (locked) {
        firstWide = Real(secondSpeed) + firstSpeed;
        firstWide *= Real(0.5f);
        secondSpeed = firstWide;
    } else
        firstWide = firstSpeed;
    wheels = engine.wheelSet;
    volatile float outgoing = firstWide + Read(base);
    wheels->table->setAngularVelocity(wheels, first, outgoing);
    wheels = engine.wheelSet;
    outgoing = Real(secondSpeed) + Read(base);
    wheels->table->setAngularVelocity(wheels, first + 1u, outgoing);
}
} // namespace
unsigned EngineRacer::DistributeDriveSpeed(volatile unsigned& target) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const Real differential = DifferentialAngularVelocityEntry(this, 0);
        auto* owner = simulationOwner;
        auto* table = owner->table;
        Publish(target, Real(Read(target)) - differential);
        Real spin = table->speed(owner);
        spin *= Real(2.23699f); // Original sharedMilesPerHourPerMetrePerSecond.
        volatile float roundedSpin = spin;
        const bool rearLocked = spin < Real(40);
        if (transmissionRecord->frontLoad < 1.0f)
            DistributeAxle<Real>(*this, 2, rearLocked, target);
        const bool frontLocked = roundedSpin < 40.0f;
        if (transmissionRecord->frontLoad > 0.0f)
            DistributeAxle<Real>(*this, 0, frontLocked, target);
        return 0;
    });
}
unsigned EngineRacer::DistributeDriveSpeedEntry(void* self, float target) {
    volatile unsigned incoming = std::bit_cast<unsigned>(target);
    return static_cast<EngineRacer*>(self)->DistributeDriveSpeed(incoming);
}
unsigned EngineRacer::LimitFreeWheelSpeeds(volatile unsigned& limit) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        auto* wheels = wheelSet;
        const unsigned count = wheels->Kind();
        for (unsigned index = 0; index < count; ++index) {
            wheels = wheelSet;
            if (wheels->Grounded(index) != 0)
                continue;
            if (index < 2) {
                if (!(transmissionRecord->frontLoad > 0.0f))
                    continue;
            } else if (!(transmissionRecord->frontLoad < 1.0f))
                continue;
            wheels = wheelSet;
            Real wide = wheels->table->angularVelocity(wheels, index);
            volatile float value = wide;
            wide *= Real(Read(limit));
            if (wide < Real(0))
                value = 0.0f;
            else if (value > 0.0f)
                value = value < Read(limit) ? float(value) : Read(limit);
            else if (value < 0.0f)
                value = value > Read(limit) ? float(value) : Read(limit);
            wheels = wheelSet;
            wheels->table->setAngularVelocity(wheels, index, value);
        }
        return 0;
    });
}
unsigned EngineRacer::LimitFreeWheelSpeedsEntry(void* self, float limit) {
    volatile unsigned incoming = std::bit_cast<unsigned>(limit);
    return static_cast<EngineRacer*>(self)->LimitFreeWheelSpeeds(incoming);
}
void EngineRacer::CutLaunchThrottle() {
    math::WithPrecision([&]<class Real>() {
        struct LaunchTable {
            void* unused;
            int (*gear)(void*);
            void* pad[4];
            Calculation (*rpm)(void*);
        };
        auto* table = reinterpret_cast<LaunchTable*>(gearbox.table);
        if (table->gear(&gearbox) <= 1)
            return;
        struct __attribute__((may_alias)) Record {
            unsigned char pad[0x2c];
            attrib::Array limits;
            volatile float threshold;
            volatile float spread;
        };
        auto* record = reinterpret_cast<Record*>(rpmLimits);
        const Real first = Real(*Sample(&record->limits, 0)) * Real(0.44703f);
        volatile float threshold = first;
        if (!(first > Real(0)))
            return;
        record = reinterpret_cast<Record*>(rpmLimits);
        const Real second = Real(*Sample(&record->limits, 1)) * Real(0.44703f);
        volatile float spread = second;
        if (!(second > Real(0)))
            return;
        table = reinterpret_cast<LaunchTable*>(gearbox.table);
        const Real rpm = table->rpm(&gearbox);
        if (!(rpm > threshold))
            return;
        volatile float share = (rpm - threshold) / spread;
        const Real clamped = math::Clamp_401d70(share, 0.0f, 1.0f);
        throttle = (Real(1) - clamped) * throttle;
    });
}
void EngineRacer::CutLaunchThrottleEntry(void* self) { static_cast<EngineRacer*>(self)->CutLaunchThrottle(); }
} // namespace nfs::car
NFS_BIND_CODE(0x00692eb0, nfs::car::EngineRacer::ReadThrottleEntry);
NFS_BIND_CODE(0x00691d40, nfs::car::EngineRacer::EngineTorqueEntry);
NFS_BIND_CODE(0x00691ac0, nfs::car::EngineRacer::GearRatioEntry);
NFS_BIND_CODE(0x00691af0, nfs::car::EngineRacer::GearTorqueScaleEntry);
NFS_BIND_CODE(0x00692140, nfs::car::EngineRacer::DifferentialAngularVelocityEntry);
NFS_BIND_CODE(0x006a0910, nfs::car::EngineRacer::BrakingTorqueEntry);
NFS_BIND_CODE(0x006922c0, nfs::car::EngineRacer::DriveWheelSlippageEntry);
NFS_BIND_CODE(0x00692380, nfs::car::EngineRacer::DistributeDriveSpeedEntry);
NFS_BIND_CODE(0x00692690, nfs::car::EngineRacer::LimitFreeWheelSpeedsEntry);
NFS_BIND_CODE(0x00692840, nfs::car::EngineRacer::CutLaunchThrottleEntry);
#endif
