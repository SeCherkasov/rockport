#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/engine_rpm_display.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/x87.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math {
float Smaller(float, float);
using SmallerFn = float(float, float);
float Clamp_401d70(float, float, float);
using Clamp_401d70Fn = float(float, float, float);
}
namespace nfs::car {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// Existing immediate physical provider signatures; their bodies are reused.
using ClutchUpdateProvider = long double NFS_THISCALL(void*, unsigned);
using RampProvider = float(unsigned, unsigned, unsigned);
using AbsoluteProvider = float(unsigned);
using BoundProvider = float(float, float, unsigned);
using GraphProvider = long double NFS_THISCALL(void*, float);
struct __attribute__((may_alias)) RawF32Word { volatile unsigned bits; };
unsigned ReadBits(const volatile float& value) {
    return reinterpret_cast<const volatile RawF32Word*>(&value)->bits;
}

// Native 6AFC2A..6AFC30 changes the wide product sign before F32
// publication. A C++ unary minus can otherwise move after an F32 spill.
inline long double NegateClutchProduct(long double product) {
    asm volatile("fchs" : "+t"(product) : : "memory");
    return product;
}

struct RacerEngineStep {
    EngineRacer& engine;
    volatile unsigned& originalStep;
    Clutch& clutch;
    const long double one = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    const long double zero = NFS_OBJ(sharedFloatZero);
    unsigned initialStep = 0;
    unsigned char blocked = 0;
    int count = 0;
    volatile float redline = 0.0f;
    volatile float idle = 0.0f;
    volatile float inertia = 0.0f;
    volatile float spin0 = 0.0f;
    volatile float spin1 = 0.0f;
    volatile float share = 0.0f;
    volatile float engaged = 0.0f;
    volatile float sign = 0.0f;
    volatile float ratio = 0.0f;
    volatile float rpm_now = 0.0f;
    volatile float torque = 0.0f;
    volatile float wheel_rpm = 0.0f;
    volatile float rate = 0.0f;
    volatile float drive = 0.0f;
    volatile float drag = 0.0f;

    RacerEngineStep(EngineRacer& owner, volatile unsigned& step)
        : engine(owner), originalStep(step), clutch(owner.simulationClutch) {}
    float Step() const {
        return std::bit_cast<float>(static_cast<unsigned>(originalStep));
    }

    bool GatherInput() {
        // 0x006AF740..0x006AF7E8: the parts, throttle, nos, ECU, induction,
        // shifting.
        RacerControlSource* const shifter = engine.controlSource;
        if (shifter == nullptr) {
            return false;
        }
        RacerWheelSet* const wheels = engine.wheelSet;
        if (wheels == nullptr) {
            return false;
        }
        if (wheels->Kind() != 4) {
            return false;
        }
        RacerSimulationOwner* owner = engine.simulationOwner;
        const unsigned mode = owner->Mode();
        owner = engine.simulationOwner;
        blocked = owner->Blocked();
        engine.throttle = engine.SimulationTable()->readThrottle(&engine);
        // Native6AF799 captures this table before Record; its NOS slot is
        // selected only after that callback and the late original-step read.
        RacerSimulationTable* const heldTable = engine.SimulationTable();
        RacerControlRecord* const part = shifter->Record();
        const unsigned level = part->nitrousLevel;
        initialStep = originalStep;
        engine.nitrousFactor =
            heldTable->updateNitrous(&engine, mode, initialStep, level);
        engine.SimulationTable()->updateEcu(&engine);
        engine.SimulationTable()->updateInduction(&engine, mode, initialStep);
        engine.SimulationTable()->advanceShift(&engine, initialStep);

        return true;
    }

    void GatherBand() {
        // 0x006AF7D9..0x006AF87E: band, inertia, spins, share.
        const unsigned char limiter = engine.SimulationTable()->hasLimiter(&engine);
        EngineRpmLimits* const tune = engine.rpmLimits;
        const float top =
            limiter != 0 ? tune->maximum : tune->unlimitedMaximum;
        redline =
            static_cast<long double>(top) * NFS_OBJ(rdata_008A9398);
        idle = static_cast<long double>(tune->minimum) *
                              NFS_OBJ(rdata_008A9398);
        inertia = EngineTuning::Inertia(&engine.engineCollection, engine.selectedGear != 1);
        spin0 =
            EngineRacer::DifferentialAngularVelocityEntry(&engine, 0);
        spin1 =
            EngineRacer::DifferentialAngularVelocityEntry(&engine, 1);
        RacerWheelSet* const counter = engine.wheelSet;
        count = counter->Count();
        const long double scaled =
            static_cast<long double>(count) * NFS_OBJ(sharedFloatQuarter);
        if (NFS_OBJ(sharedFloatQuarter) > scaled) {
            share = std::bit_cast<float>(0x3e800000u);
        } else {
            share = scaled;
        }
    }

    void GatherRatio() {
        // 0x006AF87E..0x006AF959: clutch, sign, ratio, lift.
        engaged =
            ::nfs::Named<ClutchUpdateProvider>(&Clutch::UpdateEntry)(&clutch, initialStep);
        sign = engine.selectedGear != 0
                                  ? std::bit_cast<float>(0x3f800000u)
                                  : std::bit_cast<float>(0xbf800000u);
        EngineRacer::GearRatioEntry(&engine, engine.selectedGear);
        const float drive_ratio = engine.transmissionRecord->finalDrive;
        ratio = EngineRacer::GearRatioEntry(
                                   &engine, engine.selectedGear) *
                               drive_ratio * sign;
        RacerTransmissionRecord* const tuning = engine.transmissionRecord;
        rpm_now = static_cast<long double>(engine.angularVelocity) *
                                 NFS_OBJ(rdata_008A9394);
        volatile float lift = tuning->lift;
        if (lift > zero) {
            EngineRpmLimits* const tune = engine.rpmLimits;
            const long double ramp = ::nfs::CodeAt<RampProvider>(0x00401ae0u)(
                std::bit_cast<unsigned>(static_cast<float>(rpm_now)),
                std::bit_cast<unsigned>(static_cast<float>(tune->minimum)), std::bit_cast<unsigned>(static_cast<float>(engine.boostCeilingRpm)));
            volatile float raised = (one - ramp) * lift * engine.throttle;
            const unsigned char coupled = engine.SimulationCoupling().Coupled();
            long double factor = raised;
            if (coupled != 0) {
                factor *= engaged;
            }
            ratio = (factor + one) * ratio;
        }
    }

    bool PrepareClutch() {
        // 0x006AF95D..0x006AF9FE: leave without a ratio, then the clutch.
        if (ratio == zero && engine.selectedGear != 1) {
            return false;
        }
        const int gear = engine.selectedGear;
        bool hold = false;
        float engage_time = 0.0f;
        if (gear != 0 && gear != 2) {
            if (gear == 1) {
                hold = true;
            } else {
                engage_time = std::bit_cast<float>(0x3e800000u);
            }
        } else {
            long double base = gear != 0 ? NFS_OBJ(rdata_008AAE24, .field_00)
                                         : NFS_OBJ(rdata_008ABE70);
            base = base * NFS_OBJ(rdata_008A9398) + idle;
            if (!(base >= engine.angularVelocity) || !(base >= engine.wheelAngularVelocity)) {
                engage_time = std::bit_cast<float>(0x3d4ccccdu);
            } else if (engine.throttle < NFS_OBJ(earlySharedFloat0p1)) {
                hold = true;
            } else {
                engage_time = std::bit_cast<float>(0x3d4ccccdu);
            }
        }
        if (hold) {
            if (clutch.mode == 0) {
                clutch.mode = 2;
            }
        } else {
            Clutch::EngageEntry(&clutch, engage_time);
        }

        return true;
    }

    bool GatherTorque() {
        // 0x006AF9FE..0x006AFA73: torque and what holds the engine back.
        torque =
            engine.SimulationTable()->readTorque(&engine, rpm_now);
        const long double braking =
            EngineRacer::BrakingTorqueEntry(&engine,
                std::bit_cast<unsigned>(static_cast<float>(torque)),
                std::bit_cast<unsigned>(static_cast<float>(rpm_now)));
        volatile float braking_word = braking;
        long double held;
        if (blocked != 0) {
            held = braking;
        } else {
            RacerSimulationOwner* const owner = engine.simulationOwner;
            const long double lean = owner->Lean();
            if (lean > zero && engine.throttle > zero) {
                const long double coast = engine.coastTorque;
                engine.throttle = std::bit_cast<float>(0x3f800000u);
                torque = coast * engine.nitrousFactor;
                held = zero;
            } else {
                held = braking_word;
            }
        }

        // 0x006AFA73..0x006AFB30: the wheel rpm, its rate, the blend.
        const long double old_spin = engine.wheelAngularVelocity;
        const int gear_now = engine.selectedGear;
        wheel_rpm =
            (static_cast<long double>(redline) - idle) / redline * ratio *
                spin1 +
            idle;
        const float wheel_word = wheel_rpm;
        engine.wheelAngularVelocity = wheel_word;
        rate = (static_cast<long double>(wheel_word) - old_spin) /
               Step();
        if (gear_now != 1 && clutch.mode == 0) {
            if (static_cast<long double>(sign) * held * spin0 > zero) {
                held *= NFS_OBJ(sharedVehicleAndMathNegativeOne);
            }
        }
        drive = 0.0f;
        drag = 0.0f;
        torque = (one - engine.throttle) * held +
                 static_cast<long double>(torque) * engine.throttle;
        engine.braking = torque < zero ? 1 : 0;
        if (gear_now == 1) {
            return false;
        }

        return true;
    }

    void TransferClutchTorque() {
        // 0x006AFB36..0x006AFC30: by the clutch state.
        {
            const int state = std::bit_cast<int>(static_cast<unsigned>(clutch.mode));
            if (state == 0) {
                engine.slipError = 0.0f;
                drive = torque;
                drag = -(static_cast<long double>(torque) * share);
            } else if (state == 1) {
                long double gap =
                    static_cast<long double>(engine.angularVelocity) - wheel_rpm;
                if (gap > NFS_OBJ(data_008F8DC8)) {
                    gap = NFS_OBJ(data_008F8DC8);
                } else {
                    drive = -NFS_OBJ(data_008F8DC8);
                    if (gap < drive) {
                        gap = drive;
                    }
                }
                long double gain = NFS_OBJ(data_008F8D9C, .field_00);
                const long double error =
                    (static_cast<long double>(wheel_rpm) - engine.angularVelocity) *
                    NFS_OBJ(rdata_008A9394);
                if (engine.slipError != zero &&
                    error * engine.slipError < zero &&
                    __builtin_fabsl(error) > NFS_OBJ(rdata_008AAC54, .field_00) &&
                    __builtin_fabsl(static_cast<long double>(
                        engine.slipError)) > NFS_OBJ(rdata_008AAC54, .field_00)) {
                    gain *= NFS_OBJ(sharedGeneralHalf);
                }
                engine.slipError = error;
                const long double push = gap * gain * engaged;
                drive = push;
                drag = NegateClutchProduct(push * share);
            } else if (state == 2) {
                engine.slipError = 0.0f;
            }
        }
    }

    void LoadWheels() {
        // 0x006AFC3D..0x006AFD0B: an open clutch loads the wheels.
        if (clutch.mode == 0) {
            const long double inverse = one / inertia;
            rate = (static_cast<long double>(drag) + torque) * inverse - rate;
            volatile float load = inverse;
            volatile float rear =
                one - engine.transmissionRecord->frontLoad;
            const float ratio_word = ratio;
            const unsigned ratio_bits = std::bit_cast<unsigned>(ratio_word);
            if (engine.HasFrontDrivenAxle() != 0) {
                const long double size =
                    ::nfs::CodeAt<AbsoluteProvider>(0x00401d10u)(ratio_bits);
                load = (one - rear) * size * size * NFS_OBJ(earlySharedFloat0p05) +
                       load;
            }
            long double total;
            if (engine.HasRearDrivenAxle() != 0) {
                const long double size =
                    ::nfs::CodeAt<AbsoluteProvider>(0x00401d10u)(ratio_bits);
                total = size * size * rear * NFS_OBJ(earlySharedFloat0p05) + load;
            } else {
                total = load;
            }
            volatile float lag = rate / total;
            drive = ::nfs::Named<::nfs::math::SmallerFn>(&::nfs::math::Smaller)(lag, 0.0f) +
                    drive;
            drag = drag - static_cast<long double>(lag) * share;
        }
    }

    void SettleWheelSlip() {
        // 0x006AFD18..0x006AFDDB: a spinning drive settles, or the drag clamps.
        if (clutch.mode == 0 && count > 0) {
            const long double slip = EngineRacer::DriveWheelSlippageEntry(&engine);
            volatile float behind =
                static_cast<long double>(engine.wheelAngularVelocity) - engine.angularVelocity;
            if (engine.throttle > NFS_OBJ(sharedFloat0p2) &&
                static_cast<long double>(sign) * slip >
                    NFS_OBJ(earlySharedFloat0p1) &&
                engine.selectedGear <= 2 && behind < zero) {
                const float rpm = engine.angularVelocity;
                engine.wheelAngularVelocity = rpm;
                EngineRacer::DistributeDriveSpeedEntry(
                    &engine, static_cast<long double>(rpm) / ratio);
            } else {
                volatile float bound = __builtin_fabsl(
                    static_cast<long double>(static_cast<float>(torque)));
                const float bound_word = bound;
                drag = ::nfs::CodeAt<BoundProvider>(0x00402060u)(
                           static_cast<long double>(behind) *
                               NFS_OBJ(data_008F8D9C, .field_00),
                           -bound_word, std::bit_cast<unsigned>(bound_word)) +
                       drag;
            }
        }
    }

    void ApplyLowGearDrag() {
        // 0x006AFDDF..0x006AFE43: neutral and reverse read the graph.
        {
            const int gear_mode = engine.selectedGear;
            if (gear_mode == 2 || gear_mode == 0) {
                volatile float sum = static_cast<long double>(drag) + torque;
                if (drag < torque && sum < zero) {
                    const long double curve =
                        ::nfs::CodeAt<GraphProvider>(0x00478d00u)(
                            reinterpret_cast<void*>(NFS_AT(data_008F8FD8)),
                            static_cast<long double>(sum) *
                                NFS_OBJ(sharedMillisecondsPerSecond));
                    drag = curve * engine.transmissionRecord->lowGearDrag * sum +
                           drag;
                }
            }
        }
    }

    void ApplyRpmWobble() {
        // 0x006AFE47..0x006AFEA3: the wobble of +0x1A8.
        if (engine.wobbleEndTime > zero) {
            const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
            const long double left = engine.wobbleEndTime - now;
            if (left <= zero) {
                engine.wobbleEndTime = 0.0f;
                engine.rpmWobble.Stop();
            } else {
                engine.angularVelocity =
                    (::nfs::Sine(left * NFS_OBJ(rdata_008ABE6C)) *
                         NFS_OBJ(sharedGeneralHalf) +
                     one) *
                    engine.angularVelocity;
            }
        }
    }

    void ApplyThrottleDrag() {
        // 0x006AFEA9..0x006AFF38: the throttle's drag in gear.
        {
            const int gear_drag = engine.selectedGear;
            if (gear_drag != 1 && engine.throttle > zero && gear_drag <= 2 &&
                clutch.mode == 0 && static_cast<long double>(drag) * torque < zero) {
                EngineRpmLimits* const tune = engine.rpmLimits;
                const long double ramp =
                    ::nfs::CodeAt<RampProvider>(0x00401ae0u)(
                        std::bit_cast<unsigned>(static_cast<float>(rpm_now)),
                        std::bit_cast<unsigned>(static_cast<float>(tune->minimum)),
                        std::bit_cast<unsigned>(static_cast<float>(engine.boostCeilingRpm)));
                const long double rest = one - ramp * engine.throttle;
                RacerTransmissionRecord* const tuned = engine.transmissionRecord;
                const long double cut =
                    static_cast<long double>(tuned->lowGearDrag) *
                    engine.throttle;
                const long double keep = one - rest * cut;
                drag = keep * keep * drag;
            }
        }
    }

    void PublishSpeed() {
        // 0x006AFF3A..0x006AFFF1: acceleration, rpm, free wheels, overspin.
        const long double swing =
            (static_cast<long double>(drag) + torque) / inertia;
        engine.angularAcceleration = swing;
        engine.angularVelocity = ::nfs::Named<::nfs::math::Clamp_401d70Fn>(&::nfs::math::Clamp_401d70)(
            swing * Step() + engine.angularVelocity, idle, redline);
        if (ratio != zero) {
            EngineRacer::LimitFreeWheelSpeedsEntry(
                &engine, static_cast<long double>(redline) / ratio);
        }
        if (engine.wheelAngularVelocity > redline && ratio != zero) {
            if (static_cast<long double>(drive) * ratio > zero) {
                drive = 0.0f;
            }
            const float top_word = redline;
            const long double settle = static_cast<long double>(top_word) / ratio;
            engine.wheelAngularVelocity = top_word;
            EngineRacer::DistributeDriveSpeedEntry(&engine, settle);
        }
    }

    void PublishDrive() {
        // 0x006AFFF6..0x006B0093: turbo, drive torque, smoothed rpm.
        if (drive > zero) {
            RacerTorqueBoost* const turbo = engine.torqueBoost;
            if (turbo != nullptr) {
                drive = (turbo->Factor() *
                             NFS_OBJ(sharedGeneralHalf) +
                         one) *
                        drive;
            }
        }
        engine.driveTorque = EngineRacer::GearTorqueScaleEntry(
                                  &engine, engine.selectedGear) *
                              drive * ratio;
        int shifting = 1;
        if (engine.SimulationTable()->isShifting(&engine) == 0 && clutch.mode != 2) {
            shifting = 0;
        }
        const float target = static_cast<long double>(engine.angularVelocity) *
                             NFS_OBJ(rdata_008A9394);
        volatile float target_word = target;
        const unsigned previous = engine.displayRpmBits;
        const int body_gear = engine.gearbox.Current();
        // Native6B0074 rereads S+4 after the gearbox callback.
        engine.displayRpm = EngineRpmDisplay::SmoothEntry(
            shifting, body_gear, static_cast<unsigned>(originalStep), previous,
            ReadBits(target_word), ReadBits(inertia));
    }

    void RequestNextGear() {
        // 0x006B0093..0x006B00DE: the gear the engine asks for.
        if (clutch.mode != 0) {
            engine.shiftState = 0;
            return;
        }
        RacerSimulationOwner* const owner = engine.simulationOwner;
        if (owner->Blocked() != 0) {
            engine.shiftState = 0;
            return;
        }
        const int asked = engine.selectedGear;
        engine.shiftState = engine.SimulationTable()->requestGear(
            &engine, asked,
            static_cast<long double>(engine.wheelAngularVelocity) *
                NFS_OBJ(rdata_008A9394));
    }

};

__attribute__((noinline, noipa))
void BorrowRacerSimulation(EngineRacer* engine, volatile unsigned* step) {
    engine->Simulate(*step);
}
}  // namespace

void EngineRacer::Simulate(volatile unsigned& originalStep) {
    RacerEngineStep step(*this, originalStep);
    if (!step.GatherInput()) return;
    step.GatherBand();
    step.GatherRatio();
    if (!step.PrepareClutch()) return;
    if (step.GatherTorque()) {
        step.TransferClutchTorque();
        step.LoadWheels();
        step.SettleWheelSlip();
        step.ApplyLowGearDrag();
    }
    step.ApplyRpmWobble();
    step.ApplyThrottleDrag();
    step.PublishSpeed();
    step.PublishDrive();
    step.RequestNextGear();
}

__attribute__((naked, noipa))
void NFS_THISCALL EngineRacer::SimulateEntry(void*, unsigned) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4" : : "i"(&BorrowRacerSimulation) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006af740, nfs::car::EngineRacer::SimulateEntry);
NFS_DIAGNOSTIC_CODE(0x006af740, nfs::car::EngineRacer::SimulateEntry);

#endif
