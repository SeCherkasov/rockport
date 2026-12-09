#if defined(__x86_64__)
#include "game/car/powertrain/native_dragster.h"
#include "game/car/powertrain/drivetrain_shift_points.h"
#include "game/math/calculation.h"
#include "platform/runtime_cleanup.h"
#include <bit>
namespace nfs::car {
namespace {
struct __attribute__((may_alias)) Word { volatile unsigned bits; };
void Clear(volatile float& value) { reinterpret_cast<volatile Word*>(&value)->bits = 0; }
unsigned Bits(const volatile float& value) { return reinterpret_cast<const volatile Word*>(&value)->bits; }
struct Refresh {
    EngineRacer& engine;
    PowertrainCollection vehicle{};
    bool credited = false;
    static void Run(void* context) {
        auto& self = *static_cast<Refresh*>(context);
        auto& services = *self.engine.ratingServices;
        services.copyVehicle(services.context, self.engine.shiftDriver, &self.vehicle);
        self.credited = true;
        SamplePowertrainRatings(services, &self.vehicle, &self.engine.boostCeilingRpm,
                                &self.engine.coastTorque, &self.engine.maxInductedPower);
        self.credited = false;
        services.release(services.context, &self.vehicle);
    }
    static void Release(void* context) {
        auto& self = *static_cast<Refresh*>(context);
        if (self.credited) {
            self.credited = false;
            auto& services = *self.engine.ratingServices;
            services.release(services.context, &self.vehicle);
        }
    }
};
EngineRacer& FromWobble(void* face) {
    return *reinterpret_cast<EngineRacer*>(static_cast<unsigned char*>(face) - offsetof(EngineRacer, rpmWobble));
}
}
void EngineRacer::ResolveRatingShiftPoints() {
    DrivetrainShiftPoints::Compute(&transmissionCollection, &engineCollection, &nosCollection,
                                   upshiftRpm, downshiftRpm, 10);
}
void EngineRacer::RefreshRatings() {
    ResolveRatingShiftPoints();
    Refresh state{*this};
    platform::RunWithRuntimeCleanup(Refresh::Run, Refresh::Release, &state);
}
void EngineRacer::ResetRuntimeState() {
    EngineRpmLimits* const held = rpmLimits;
    Clear(driveTorque);
    math::WithPrecision([&]<class Real>() {
        const Real scaled = Real(held->minimum) * std::bit_cast<float>(0x3dd67750u);
        angularAccelerationBits = 0;
        angularVelocity = float(scaled);
    });
    displayRpmBits = Bits(held->minimum);
    Clear(wheelAngularVelocity);
    simulationClutch.mode = 0;
    simulationClutch.remainingTime.bits = 0;
    shiftTimerBits = 0;
    unk_90Word = 0;
    unk_94Word = 0;
    Clear(boostFraction);
    pendingRatio = 0;
    shiftState = 0;
    selectedGear = 2;
    unk_100 = 0;
    Clear(slipError);
    Clear(throttle);
    nitrousFactor = 1.0f;
    sportShiftHoldBits = 0;
    RefreshRatings();
}
bool EngineRacer::BlowEngine() {
    if (blown) return false;
    Clear(wobbleEndTime);
    blown = 1;
    shiftEvents->Publish({ShiftEventKind::EngineBlown, shiftDriver->ownerKey, 0, 0, 0, 0, 0});
    return true;
}
void EngineRacer::Repair() { Clear(wobbleEndTime); blown = 0; }
bool EngineRacer::BlowEngineEntry(void* face) { return FromWobble(face).BlowEngine(); }
void EngineDragster::ResetShiftBoost() {
    ResetRuntimeState();
    shiftStrength.bits = 0;
    Clear(bonusDuration);
    Clear(bonusStrength);
    Clear(normalizedRpm);
}
bool EngineDragster::BlowShiftBoost() {
    if (!BlowEngine()) return false;
    blownTorqueBits = 0x3f800000u;
    return true;
}
void EngineDragster::Repair() { EngineRacer::Repair(); blownTorqueBits = 0; }
bool EngineDragster::BlowShiftBoostEntry(void* face) {
    return static_cast<EngineDragster&>(FromWobble(face)).BlowShiftBoost();
}
}
#endif
