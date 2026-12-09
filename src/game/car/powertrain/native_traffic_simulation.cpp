#if defined(__x86_64__)
#include "game/car/powertrain/enginetraffic.h"
#include "game/math/scalar/scalar_math.h"
#include "game/math/scalar/scalar_selection.h"
#include "game/math/scalar/interval.h"
#include "core/hook.h"
#include <bit>
namespace nfs::math {
float Clamp_401d70(float, float, float);
}
namespace nfs::car {
namespace {

template <class Real> struct TrafficEngineStep {
    EngineTraffic& engine;
    volatile unsigned& originalStep;
    volatile float redline{};
    volatile float idle{};
    volatile float limiter{};
    volatile float inertia{};
    volatile float spin{};
    volatile float ratio{};
    volatile float torque{};
    float driveGate{};

    float Step() const { return std::bit_cast<float>(static_cast<unsigned>(originalStep)); }

    bool GatherInput() {
        TrafficEngineSource* const initialSource = engine.simulationSource;
        if (initialSource == nullptr)
            return false;
        TrafficEngineOwner* const owner = engine.simulationOwner;
        if (owner == nullptr || owner->Kind() != 4)
            return false;
        TrafficEngineSource* const current = engine.simulationSource;
        TrafficThrottleRecord* const record = current->Record();
        engine.throttleBits = record->throttleBits;
        initialSource->Record();
        // This is a copied outgoing formal. The enclosing originalStep remains
        // borrowed and is read afresh at each subsequent native step use.
        EngineTraffic::AdvanceShiftingEntry(&engine, static_cast<unsigned>(originalStep));
        return true;
    }

    void GatherLimits() {
        TrafficEngineRecord* const tune = engine.simulationRecord;
        redline = static_cast<Real>(tune->redlineRpm) * Real(std::bit_cast<float>(0x3dd67750u));
        idle = static_cast<Real>(tune->idleRpm) * Real(std::bit_cast<float>(0x3dd67750u));
        limiter = static_cast<Real>(redline) * engine.throttle;
        inertia = EngineTuning::Inertia(&engine.engineCollection, 1);
        spin = EngineTraffic::DifferentialAngularVelocityEntry(&engine);
        driveGate = engine.shiftHold > Real(0) ? 0.0f : 1.0f;
        torque = 0.0f;
    }

    void GatherRatio() {
        const int gear = engine.selectedGear;
        const float sign = gear != 0 ? 1.0f : -1.0f;
        const unsigned scaleBits = engine.transmissionRecord->finalDriveBits;
        const Real geared =
            Real(EngineTraffic::GearRatioEntry(&engine, gear)) * std::bit_cast<float>(scaleBits);
        const unsigned boostBits = engine.transmissionRecord->boostBits;
        ratio = geared * sign;
        const float boost = std::bit_cast<float>(boostBits);
        if (boost > Real(0)) {
            const Real ramp =
                math::InverseLerp_401ae0(static_cast<Real>(engine.angularVelocity) * Real(9.549296f),
                                         engine.simulationRecord->idleRpm, engine.boostCeilingRpm);
            ratio = ((Real(1) - ramp) * boost * driveGate * engine.throttle + Real(1)) * ratio;
        }
    }

    bool NeedsFreeRev() {
        float probe[3] = {0.0f, 0.0f, 0.0f};
        TrafficEngineVehicle* const vehicle = engine.simulationVehicle;
        TrafficEngineBody* const body = vehicle->Body();
        body->ReadProbe(probe);
        const bool low = *static_cast<const volatile float*>(&probe[1]) < Real(0.3f);
        const int gear = engine.selectedGear;
        engine.rpmLimited = 0;
        return gear == 1 || low || ratio == Real(0);
    }

    void FreeRev() {
        volatile float at = static_cast<Real>(engine.angularVelocity) * Real(9.549296f);
        const float rpm = at;
        volatile float drive = Real(EngineTuning::Torque(engine.TorqueCollection(), rpm)) * Real(1.3558f);
        const Real brake = EngineTraffic::BrakingTorqueEntry(
            &engine, std::bit_cast<unsigned>(static_cast<float>(drive)), std::bit_cast<unsigned>(rpm));
        volatile float acceleration =
            ((Real(1) - engine.throttle) * brake + static_cast<Real>(drive) * engine.throttle) / inertia;
        const Real next = static_cast<Real>(acceleration) * Step() * Real(4) + engine.angularVelocity;
        engine.angularVelocity = next;
        Real held;
        if (acceleration > Real(0)) {
            held = next < limiter ? next : static_cast<Real>(limiter);
        } else {
            held = next > limiter ? next : static_cast<Real>(limiter);
        }
        engine.driveTorque = 0.0f;
        engine.targetAngularVelocity = idle;
        driveGate = 0.0f;
        engine.angularVelocity = held;
    }

    void FollowWheels() {
        volatile float at = static_cast<Real>(engine.angularVelocity) * Real(9.549296f);
        const float rpmAt = at;
        volatile float point = EngineTraffic::TorquePointEntry(&engine, std::bit_cast<unsigned>(rpmAt));
        Real brake = EngineTraffic::BrakingTorqueEntry(
            &engine, std::bit_cast<unsigned>(static_cast<float>(point)), std::bit_cast<unsigned>(rpmAt));
        const Real drive = static_cast<Real>(ratio) * spin;
        volatile float wheel = drive;
        if (drive < Real(0)) {
            brake *= Real(-1);
        }
        if (spin == Real(0))
            brake = Real(0);
        const Real rest = Real(1) - engine.throttle;
        torque = rest * brake + static_cast<Real>(point) * engine.throttle;
        const Real inverse = Real(1) / redline;
        volatile float rpm = (static_cast<Real>(redline) - idle) * inverse * wheel + idle;
        bool aboveRedline = rpm > redline;
        // Native6A36F8 FCOMP precedes6A36FC target publication. Materialize
        // that comparison across the store without narrowing inverse/brake.
        __asm__ volatile("" : "+r"(aboveRedline) : : "memory");
        engine.targetAngularVelocity = rpm;
        if (aboveRedline) {
            torque = (static_cast<Real>(rpm) * inverse - Real(1) + rest) * brake;
        }
        SettleWheelRpm(rpm);
    }

    void SettleWheelRpm(float rpm) {
        if (rpm > limiter) {
            const float gap = rpm - engine.angularVelocity;
            const float room = math::AbsoluteValue(0.0f) / inertia * Step();
            const Real next = static_cast<Real>(math::Smaller(room, gap)) + engine.angularVelocity;
            engine.rpmLimited = 1;
            engine.angularVelocity = next;
        } else if (rpm == limiter) {
            torque = 0.0f;
        } else if (rpm < limiter) {
            Real reach = static_cast<Real>(torque) / inertia * Step();
            Real drop = engine.angularVelocity;
            // Native6A37A8 completes the reach FMUL, then FLD current speed,
            // before6A37B2 replaces the original step by rounded RPM bits.
            originalStep = std::bit_cast<unsigned>(rpm);
            drop -= Step();
            if (drop > reach) {
                engine.angularVelocity = engine.angularVelocity - reach * Real(4);
            } else if (drop < -reach) {
                engine.angularVelocity = reach + engine.angularVelocity;
            } else {
                engine.angularVelocityBits = static_cast<unsigned>(originalStep);
            }
            engine.angularVelocity = math::Smaller(engine.angularVelocity, limiter);
        }
    }

    void Publish() {
        engine.angularVelocity = math::Clamp_401d70(engine.angularVelocity, idle, redline);
        engine.driveTorque = Real(EngineTraffic::GearTorqueScaleEntry(&engine, engine.selectedGear)) * ratio *
                             torque * driveGate;
        engine.displayRpm = static_cast<Real>(engine.angularVelocity) * Real(9.549296f);
    }
};

} // namespace

void EngineTraffic::Simulate(volatile unsigned& originalStep) {
    math::WithPrecision([&]<class Real>() {
        TrafficEngineStep<Real> step{*this, originalStep};
        if (!step.GatherInput())
            return;
        step.GatherLimits();
        step.GatherRatio();
        if (step.NeedsFreeRev())
            step.FreeRev();
        else
            step.FollowWheels();
        step.Publish();
    });
}

void EngineTraffic::SimulateEntry(void* self, unsigned input) {
    static_cast<EngineTraffic*>(self)->Simulate(input);
}
} // namespace nfs::car
NFS_BIND_CODE(0x006a3480, nfs::car::EngineTraffic::SimulateEntry);

#endif
