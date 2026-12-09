#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/powertrain/enginetraffic.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math {
float InverseLerp_401ae0(float, float, float);
float AbsoluteValue(float);
float Smaller(float, float);
float Clamp_401d70(float, float, float);
}
namespace nfs::attrib {
long double Physics_Info_Torque(void*, float);
}
namespace nfs::car {
namespace {

// NFS_OBJ resolves its typed live-data address through this existing helper.
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// Reused immediate provider signatures, without expanding their bodies.
using ShiftProvider = void NFS_THISCALL(void*, unsigned);

struct TrafficEngineStep {
    EngineTraffic& engine;
    volatile unsigned& originalStep;
    volatile float redline;
    volatile float idle;
    volatile float limiter;
    volatile float inertia;
    volatile float spin;
    volatile float ratio;
    volatile float torque;
    float driveGate;

    float Step() const {
        return std::bit_cast<float>(static_cast<unsigned>(originalStep));
    }

    bool GatherInput() {
        TrafficEngineSource* const initialSource = engine.simulationSource;
        if (initialSource == nullptr) return false;
        TrafficEngineOwner* const owner = engine.simulationOwner;
        if (owner == nullptr || owner->Kind() != 4) return false;
        TrafficEngineSource* const current = engine.simulationSource;
        TrafficThrottleRecord* const record = current->Record();
        engine.throttleBits = record->throttleBits;
        initialSource->Record();
        // This is a copied outgoing formal. The enclosing originalStep remains
        // borrowed and is read afresh at each subsequent native step use.
        Named<ShiftProvider>(&EngineTraffic::AdvanceShiftingEntry)(
            &engine, static_cast<unsigned>(originalStep));
        return true;
    }

    void GatherLimits() {
        TrafficEngineRecord* const tune = engine.simulationRecord;
        redline = static_cast<long double>(tune->redlineRpm) *
                  NFS_OBJ(rdata_008A9398);
        idle = static_cast<long double>(tune->idleRpm) *
               NFS_OBJ(rdata_008A9398);
        limiter = static_cast<long double>(redline) * engine.throttle;
        inertia = EngineTuning::Inertia(&engine.engineCollection, 1);
        spin = EngineTraffic::DifferentialAngularVelocityEntry(&engine);
        driveGate = engine.shiftHold > NFS_OBJ(sharedFloatZero) ? 0.0f : 1.0f;
        torque = 0.0f;
    }

    void GatherRatio() {
        const int gear = engine.selectedGear;
        const float sign = gear != 0 ? 1.0f : -1.0f;
        const unsigned scaleBits = engine.transmissionRecord->finalDriveBits;
        const long double geared = EngineTraffic::GearRatioEntry(
            &engine, gear) * std::bit_cast<float>(scaleBits);
        const unsigned boostBits = engine.transmissionRecord->boostBits;
        ratio = geared * sign;
        const float boost = std::bit_cast<float>(boostBits);
        if (boost > NFS_OBJ(sharedFloatZero)) {
            const long double ramp = math::InverseLerp_401ae0(
                static_cast<long double>(engine.angularVelocity) *
                    NFS_OBJ(rdata_008A9394),
                engine.simulationRecord->idleRpm, engine.boostCeilingRpm);
            ratio = ((NFS_OBJ(sharedUnitAndBaseInterface, .unity) - ramp) * boost *
                         driveGate * engine.throttle +
                     NFS_OBJ(sharedUnitAndBaseInterface, .unity)) * ratio;
        }
    }

    bool NeedsFreeRev() {
        float probe[3] = {0.0f, 0.0f, 0.0f};
        TrafficEngineVehicle* const vehicle = engine.simulationVehicle;
        TrafficEngineBody* const body = vehicle->Body();
        body->ReadProbe(probe);
        const bool low = *static_cast<const volatile float*>(&probe[1]) <
                         NFS_OBJ(sharedFloat0p3);
        const int gear = engine.selectedGear;
        engine.rpmLimited = 0;
        return gear == 1 || low || ratio == NFS_OBJ(sharedFloatZero);
    }

    void FreeRev() {
        volatile float at = static_cast<long double>(engine.angularVelocity) *
                            NFS_OBJ(rdata_008A9394);
        const float rpm = at;
        volatile float drive = attrib::Physics_Info_Torque(
            engine.TorqueCollection(), rpm) * NFS_OBJ(rdata_008A938C);
        const long double brake = EngineTraffic::BrakingTorqueEntry(
            &engine, std::bit_cast<unsigned>(static_cast<float>(drive)),
            std::bit_cast<unsigned>(rpm));
        volatile float acceleration =
            ((NFS_OBJ(sharedUnitAndBaseInterface, .unity) - engine.throttle) * brake +
             static_cast<long double>(drive) * engine.throttle) / inertia;
        const long double next = static_cast<long double>(acceleration) *
            Step() * NFS_OBJ(earlySharedFloatFour, .four) + engine.angularVelocity;
        engine.angularVelocity = next;
        long double held;
        if (acceleration > NFS_OBJ(sharedFloatZero)) {
            held = next < limiter ? next : static_cast<long double>(limiter);
        } else {
            held = next > limiter ? next : static_cast<long double>(limiter);
        }
        engine.driveTorque = 0.0f;
        engine.targetAngularVelocity = idle;
        driveGate = 0.0f;
        engine.angularVelocity = held;
    }

    void FollowWheels() {
        volatile float at = static_cast<long double>(engine.angularVelocity) *
                            NFS_OBJ(rdata_008A9394);
        const float rpmAt = at;
        volatile float point = EngineTraffic::TorquePointEntry(
            &engine, std::bit_cast<unsigned>(rpmAt));
        long double brake = EngineTraffic::BrakingTorqueEntry(
            &engine, std::bit_cast<unsigned>(static_cast<float>(point)),
            std::bit_cast<unsigned>(rpmAt));
        const long double drive = static_cast<long double>(ratio) * spin;
        volatile float wheel = drive;
        if (drive < NFS_OBJ(sharedFloatZero)) {
            brake *= NFS_OBJ(sharedVehicleAndMathNegativeOne);
        }
        if (spin == NFS_OBJ(sharedFloatZero)) brake = NFS_OBJ(sharedFloatZero);
        const long double rest = NFS_OBJ(sharedUnitAndBaseInterface, .unity) -
                                 engine.throttle;
        torque = rest * brake + static_cast<long double>(point) * engine.throttle;
        const long double inverse = NFS_OBJ(sharedUnitAndBaseInterface, .unity) / redline;
        volatile float rpm = (static_cast<long double>(redline) - idle) *
                            inverse * wheel + idle;
        bool aboveRedline = rpm > redline;
        // Native6A36F8 FCOMP precedes6A36FC target publication. Materialize
        // that comparison across the store without narrowing inverse/brake.
        __asm__ volatile("" : "+r"(aboveRedline) : : "memory");
        engine.targetAngularVelocity = rpm;
        if (aboveRedline) {
            torque = (static_cast<long double>(rpm) * inverse -
                      NFS_OBJ(sharedUnitAndBaseInterface, .unity) + rest) * brake;
        }
        SettleWheelRpm(rpm);
    }

    void SettleWheelRpm(float rpm) {
        if (rpm > limiter) {
            const float gap = rpm - engine.angularVelocity;
            const float room = math::AbsoluteValue(0.0f) / inertia * Step();
            const long double next = static_cast<long double>(math::Smaller(room, gap)) +
                                     engine.angularVelocity;
            engine.rpmLimited = 1;
            engine.angularVelocity = next;
        } else if (rpm == limiter) {
            torque = 0.0f;
        } else if (rpm < limiter) {
            long double reach = static_cast<long double>(torque) / inertia * Step();
            long double drop = engine.angularVelocity;
            // Native6A37A8 completes the reach FMUL, then FLD current speed,
            // before6A37B2 replaces the original step by rounded RPM bits.
            __asm__ volatile("" : "+t"(drop), "+u"(reach) : : "memory");
            originalStep = std::bit_cast<unsigned>(rpm);
            drop -= Step();
            if (drop > reach) {
                engine.angularVelocity = engine.angularVelocity -
                    reach * NFS_OBJ(earlySharedFloatFour, .four);
            } else if (drop < -reach) {
                engine.angularVelocity = reach + engine.angularVelocity;
            } else {
                engine.angularVelocityBits = static_cast<unsigned>(originalStep);
            }
            engine.angularVelocity = math::Smaller(engine.angularVelocity, limiter);
        }
    }

    void Publish() {
        engine.angularVelocity = math::Clamp_401d70(
            engine.angularVelocity, idle, redline);
        engine.driveTorque = EngineTraffic::GearTorqueScaleEntry(
            &engine, engine.selectedGear) * ratio * torque * driveGate;
        engine.displayRpm = static_cast<long double>(engine.angularVelocity) *
                            NFS_OBJ(rdata_008A9394);
    }
};

__attribute__((noinline, noipa))
void BorrowTrafficSimulation(EngineTraffic* engine, volatile unsigned* originalStep) {
    engine->Simulate(*originalStep);
}
}  // namespace

void EngineTraffic::Simulate(volatile unsigned& originalStep) {
    TrafficEngineStep step{*this, originalStep};
    if (!step.GatherInput()) return;
    step.GatherLimits();
    step.GatherRatio();
    if (step.NeedsFreeRev()) step.FreeRev();
    else step.FollowWheels();
    step.Publish();
}

__attribute__((naked, noipa))
void NFS_THISCALL EngineTraffic::SimulateEntry(void*, unsigned) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4" : : "i"(&BorrowTrafficSimulation) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006a3480, nfs::car::EngineTraffic::SimulateEntry);
NFS_DIAGNOSTIC_CODE(0x006a3480, nfs::car::EngineTraffic::SimulateEntry);

#endif
