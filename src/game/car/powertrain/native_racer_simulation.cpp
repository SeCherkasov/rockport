#if defined(__x86_64__)
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/engine_rpm_display.h"
#include "game/car/powertrain/native_racer_tuning.h"
#include "game/math/scalar/scalar_math.h"
#include "game/math/scalar/scalar_selection.h"
#include "game/math/scalar/interval.h"
#include "game/math/native_transcendentals.h"
#include "game/sim/clock.h"
#include "core/hook.h"
#include <bit>
#include <cmath>
namespace nfs::math {
float Clamp_401d70(float, float, float);
}
namespace nfs::car {
namespace {

float Ramp(unsigned value, unsigned low, unsigned high) {
    return math::InverseLerp_401ae0(std::bit_cast<float>(value), std::bit_cast<float>(low),
                                    std::bit_cast<float>(high));
}
float Bound(float value, float low, unsigned high) {
    return math::LargerThenCapped(value, low, std::bit_cast<float>(high));
}
math::Calculation Graph(float value) {
    return math::SampleParameterGraph(&racerLowGearDragGraph, std::bit_cast<unsigned>(value));
}
struct __attribute__((may_alias)) RawF32Word {
    volatile unsigned bits;
};
unsigned ReadBits(const volatile float& value) {
    return reinterpret_cast<const volatile RawF32Word*>(&value)->bits;
}

// Native 6AFC2A..6AFC30 changes the wide product sign before F32
// publication. A C++ unary minus can otherwise move after an F32 spill.
template <class Real> Real NegateClutchProduct(Real product) { return -product; }

template <class Real> struct RacerEngineStep {
    EngineRacer& engine;
    volatile unsigned& originalStep;
    Clutch& clutch;
    const Real one = Real(1);
    const Real zero = Real(0);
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
    float Step() const { return std::bit_cast<float>(static_cast<unsigned>(originalStep)); }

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
        const std::uintptr_t mode = owner->Mode();
        owner = engine.simulationOwner;
        blocked = owner->Blocked();
        engine.throttle = engine.SimulationTable()->readThrottle(&engine);
        // Native6AF799 captures this table before Record; its NOS slot is
        // selected only after that callback and the late original-step read.
        RacerSimulationTable* const heldTable = engine.SimulationTable();
        RacerControlRecord* const part = shifter->Record();
        const unsigned level = part->nitrousLevel;
        initialStep = originalStep;
        engine.nitrousFactor = heldTable->updateNitrous(&engine, mode, initialStep, level);
        engine.SimulationTable()->updateEcu(&engine);
        engine.SimulationTable()->updateInduction(&engine, mode, initialStep);
        engine.SimulationTable()->advanceShift(&engine, initialStep);

        return true;
    }

    void GatherBand() {
        // 0x006AF7D9..0x006AF87E: band, inertia, spins, share.
        const unsigned char limiter = engine.SimulationTable()->hasLimiter(&engine);
        EngineRpmLimits* const tune = engine.rpmLimits;
        const float top = limiter != 0 ? tune->maximum : tune->unlimitedMaximum;
        redline = static_cast<Real>(top) * Real(std::bit_cast<float>(0x3dd67750u));
        idle = static_cast<Real>(tune->minimum) * Real(std::bit_cast<float>(0x3dd67750u));
        inertia = EngineTuning::Inertia(&engine.engineCollection, engine.selectedGear != 1);
        spin0 = EngineRacer::DifferentialAngularVelocityEntry(&engine, 0);
        spin1 = EngineRacer::DifferentialAngularVelocityEntry(&engine, 1);
        RacerWheelSet* const counter = engine.wheelSet;
        count = counter->Count();
        const Real scaled = static_cast<Real>(count) * Real(0.25f);
        if (Real(0.25f) > scaled) {
            share = std::bit_cast<float>(0x3e800000u);
        } else {
            share = scaled;
        }
    }

    void GatherRatio() {
        // 0x006AF87E..0x006AF959: clutch, sign, ratio, lift.
        engaged = Real(Clutch::UpdateEntry(&clutch, initialStep));
        sign =
            engine.selectedGear != 0 ? std::bit_cast<float>(0x3f800000u) : std::bit_cast<float>(0xbf800000u);
        EngineRacer::GearRatioEntry(&engine, engine.selectedGear);
        const float drive_ratio = engine.transmissionRecord->finalDrive;
        ratio = Real(EngineRacer::GearRatioEntry(&engine, engine.selectedGear)) * drive_ratio * sign;
        RacerTransmissionRecord* const tuning = engine.transmissionRecord;
        rpm_now = static_cast<Real>(engine.angularVelocity) * Real(9.549296f);
        volatile float lift = tuning->lift;
        if (lift > zero) {
            EngineRpmLimits* const tune = engine.rpmLimits;
            const Real ramp = Ramp(std::bit_cast<unsigned>(static_cast<float>(rpm_now)),
                                   std::bit_cast<unsigned>(static_cast<float>(tune->minimum)),
                                   std::bit_cast<unsigned>(static_cast<float>(engine.boostCeilingRpm)));
            volatile float raised = (one - ramp) * lift * engine.throttle;
            const unsigned char coupled = engine.SimulationCoupling().Coupled();
            Real factor = raised;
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
            Real base = gear != 0 ? Real(800.0f) : Real(2400.0f);
            base = base * Real(std::bit_cast<float>(0x3dd67750u)) + idle;
            if (!(base >= engine.angularVelocity) || !(base >= engine.wheelAngularVelocity)) {
                engage_time = std::bit_cast<float>(0x3d4ccccdu);
            } else if (engine.throttle < Real(0.1f)) {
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
        torque = engine.SimulationTable()->readTorque(&engine, rpm_now);
        const Real braking =
            EngineRacer::BrakingTorqueEntry(&engine, std::bit_cast<unsigned>(static_cast<float>(torque)),
                                            std::bit_cast<unsigned>(static_cast<float>(rpm_now)));
        volatile float braking_word = braking;
        Real held;
        if (blocked != 0) {
            held = braking;
        } else {
            RacerSimulationOwner* const owner = engine.simulationOwner;
            const Real lean = owner->Lean();
            if (lean > zero && engine.throttle > zero) {
                const Real coast = engine.coastTorque;
                engine.throttle = std::bit_cast<float>(0x3f800000u);
                torque = coast * engine.nitrousFactor;
                held = zero;
            } else {
                held = braking_word;
            }
        }

        // 0x006AFA73..0x006AFB30: the wheel rpm, its rate, the blend.
        const Real old_spin = engine.wheelAngularVelocity;
        const int gear_now = engine.selectedGear;
        wheel_rpm = (static_cast<Real>(redline) - idle) / redline * ratio * spin1 + idle;
        const float wheel_word = wheel_rpm;
        engine.wheelAngularVelocity = wheel_word;
        rate = (static_cast<Real>(wheel_word) - old_spin) / Step();
        if (gear_now != 1 && clutch.mode == 0) {
            if (static_cast<Real>(sign) * held * spin0 > zero) {
                held *= Real(-1);
            }
        }
        drive = 0.0f;
        drag = 0.0f;
        torque = (one - engine.throttle) * held + static_cast<Real>(torque) * engine.throttle;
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
                drag = -(static_cast<Real>(torque) * share);
            } else if (state == 1) {
                Real gap = static_cast<Real>(engine.angularVelocity) - wheel_rpm;
                if (gap > Real(racerClutchGap)) {
                    gap = Real(racerClutchGap);
                } else {
                    drive = -Real(racerClutchGap);
                    if (gap < drive) {
                        gap = drive;
                    }
                }
                Real gain = Real(racerClutchTuning.gain);
                const Real error = (static_cast<Real>(wheel_rpm) - engine.angularVelocity) * Real(9.549296f);
                if (engine.slipError != zero && error * engine.slipError < zero &&
                    std::fabs(error) > Real(2000.0f) &&
                    std::fabs(static_cast<Real>(engine.slipError)) > Real(2000.0f)) {
                    gain *= Real(0.5f);
                }
                engine.slipError = error;
                const Real push = gap * gain * engaged;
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
            const Real inverse = one / inertia;
            rate = (static_cast<Real>(drag) + torque) * inverse - rate;
            volatile float load = inverse;
            volatile float rear = one - engine.transmissionRecord->frontLoad;
            const float ratio_word = ratio;
            const unsigned ratio_bits = std::bit_cast<unsigned>(ratio_word);
            if (engine.HasFrontDrivenAxle() != 0) {
                const Real size = math::AbsoluteValue(std::bit_cast<float>(ratio_bits));
                load = (one - rear) * size * size * Real(0.05f) + load;
            }
            Real total;
            if (engine.HasRearDrivenAxle() != 0) {
                const Real size = math::AbsoluteValue(std::bit_cast<float>(ratio_bits));
                total = size * size * rear * Real(0.05f) + load;
            } else {
                total = load;
            }
            volatile float lag = rate / total;
            drive = ::nfs::math::Smaller(lag, 0.0f) + drive;
            drag = drag - static_cast<Real>(lag) * share;
        }
    }

    void SettleWheelSlip() {
        // 0x006AFD18..0x006AFDDB: a spinning drive settles, or the drag clamps.
        if (clutch.mode == 0 && count > 0) {
            const Real slip = EngineRacer::DriveWheelSlippageEntry(&engine);
            volatile float behind = static_cast<Real>(engine.wheelAngularVelocity) - engine.angularVelocity;
            if (engine.throttle > Real(0.2f) && static_cast<Real>(sign) * slip > Real(0.1f) &&
                engine.selectedGear <= 2 && behind < zero) {
                const float rpm = engine.angularVelocity;
                engine.wheelAngularVelocity = rpm;
                EngineRacer::DistributeDriveSpeedEntry(&engine, static_cast<Real>(rpm) / ratio);
            } else {
                volatile float bound = std::fabs(static_cast<Real>(static_cast<float>(torque)));
                const float bound_word = bound;
                drag = Bound(static_cast<Real>(behind) * Real(racerClutchTuning.gain), -bound_word,
                             std::bit_cast<unsigned>(bound_word)) +
                       drag;
            }
        }
    }

    void ApplyLowGearDrag() {
        // 0x006AFDDF..0x006AFE43: neutral and reverse read the graph.
        {
            const int gear_mode = engine.selectedGear;
            if (gear_mode == 2 || gear_mode == 0) {
                volatile float sum = static_cast<Real>(drag) + torque;
                if (drag < torque && sum < zero) {
                    const Real curve = Graph(static_cast<Real>(sum) * Real(1000.0f));
                    drag = curve * engine.transmissionRecord->lowGearDrag * sum + drag;
                }
            }
        }
    }

    void ApplyRpmWobble() {
        // 0x006AFE47..0x006AFEA3: the wobble of +0x1A8.
        if (engine.wobbleEndTime > zero) {
            const Real now = ::nfs::sim::SimulationClock::ElapsedSeconds();
            const Real left = engine.wobbleEndTime - now;
            if (left <= zero) {
                engine.wobbleEndTime = 0.0f;
                engine.rpmWobble.Stop();
            } else {
                Real wobble = ::nfs::Sine(left * Real(75.398224f)) * 0.5f;
                wobble += one;
                engine.angularVelocity = wobble * engine.angularVelocity;
            }
        }
    }

    void ApplyThrottleDrag() {
        // 0x006AFEA9..0x006AFF38: the throttle's drag in gear.
        {
            const int gear_drag = engine.selectedGear;
            if (gear_drag != 1 && engine.throttle > zero && gear_drag <= 2 && clutch.mode == 0 &&
                static_cast<Real>(drag) * torque < zero) {
                EngineRpmLimits* const tune = engine.rpmLimits;
                const Real ramp = Ramp(std::bit_cast<unsigned>(static_cast<float>(rpm_now)),
                                       std::bit_cast<unsigned>(static_cast<float>(tune->minimum)),
                                       std::bit_cast<unsigned>(static_cast<float>(engine.boostCeilingRpm)));
                const Real rest = one - ramp * engine.throttle;
                RacerTransmissionRecord* const tuned = engine.transmissionRecord;
                const Real cut = static_cast<Real>(tuned->lowGearDrag) * engine.throttle;
                const Real keep = one - rest * cut;
                drag = keep * keep * drag;
            }
        }
    }

    void PublishSpeed() {
        // 0x006AFF3A..0x006AFFF1: acceleration, rpm, free wheels, overspin.
        const Real swing = (static_cast<Real>(drag) + torque) / inertia;
        engine.angularAcceleration = swing;
        engine.angularVelocity =
            ::nfs::math::Clamp_401d70(swing * Step() + engine.angularVelocity, idle, redline);
        if (ratio != zero) {
            EngineRacer::LimitFreeWheelSpeedsEntry(&engine, static_cast<Real>(redline) / ratio);
        }
        if (engine.wheelAngularVelocity > redline && ratio != zero) {
            if (static_cast<Real>(drive) * ratio > zero) {
                drive = 0.0f;
            }
            const float top_word = redline;
            const Real settle = static_cast<Real>(top_word) / ratio;
            engine.wheelAngularVelocity = top_word;
            EngineRacer::DistributeDriveSpeedEntry(&engine, settle);
        }
    }

    void PublishDrive() {
        // 0x006AFFF6..0x006B0093: turbo, drive torque, smoothed rpm.
        if (drive > zero) {
            RacerTorqueBoost* const turbo = engine.torqueBoost;
            if (turbo != nullptr) {
                drive = (Real(turbo->Factor()) * Real(0.5f) + one) * drive;
            }
        }
        engine.driveTorque =
            Real(EngineRacer::GearTorqueScaleEntry(&engine, engine.selectedGear)) * drive * ratio;
        int shifting = 1;
        if (engine.SimulationTable()->isShifting(&engine) == 0 && clutch.mode != 2) {
            shifting = 0;
        }
        const float target = static_cast<Real>(engine.angularVelocity) * Real(9.549296f);
        volatile float target_word = target;
        const unsigned previous = engine.displayRpmBits;
        const int body_gear = engine.gearbox.Current();
        // Native6B0074 rereads S+4 after the gearbox callback.
        engine.displayRpm =
            EngineRpmDisplay::SmoothEntry(shifting, body_gear, static_cast<unsigned>(originalStep), previous,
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
            &engine, asked, static_cast<Real>(engine.wheelAngularVelocity) * Real(9.549296f));
    }
};

} // namespace

void EngineRacer::Simulate(volatile unsigned& originalStep) {
    math::WithPrecision([&]<class Real>() {
        RacerEngineStep<Real> step(*this, originalStep);
        if (!step.GatherInput())
            return;
        step.GatherBand();
        step.GatherRatio();
        if (!step.PrepareClutch())
            return;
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
    });
}

void EngineRacer::SimulateEntry(void* self, unsigned step) {
    static_cast<EngineRacer*>(self)->Simulate(step);
}
} // namespace nfs::car
NFS_BIND_CODE(0x006af740, nfs::car::EngineRacer::SimulateEntry);
NFS_DIAGNOSTIC_CODE(0x006af740, nfs::car::EngineRacer::SimulateEntry);

#endif
