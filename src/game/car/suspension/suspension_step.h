#pragma once
#include "game/car/suspension/chassis_state.h"
#include "game/math/calculation.h"

namespace nfs::car {
struct Chassis;
struct RigidBodyDynamics;
struct RacerDriveTorque;
struct SimpleDriveTorque;
struct RacerWheelSuspension;
struct SimpleWheelSuspension;
struct SuspensionSpline;
struct ChassisJumpStabilizer;

// Pointer-free numeric wheel view shared with the force passes. Unknown words
// are retained because the frame operation publishes to them individually.
struct __attribute__((may_alias)) SuspensionStepWheel {
    unsigned char unknown00[0x5c];
    ChassisStateVector force;
    unsigned char unknown68[0xc];
    ChassisStateScalar anchorZ;
    unsigned char unknown78[0x38];
    ChassisStateScalar counter;
    unsigned char unknownB4[0x10];
    volatile unsigned char mode;
    unsigned char unknownC5[3];
    ChassisStateScalar scale;
    unsigned char unknownCC[4];
    volatile unsigned wordD0, wordD4, wordD8, wordDC, wordE0;
    ChassisStateScalar traction;
    volatile unsigned wordE8, wordEC, wordF0, wordF4, wordF8, wordFC;
    volatile unsigned word100, word104, word108, word10C, word110, word114;
    ChassisStateScalar simpleSlip, simpleLateral, racerTraction, racerSlip;
    ChassisStateScalar racerLateral, word12C, word130, word134, word138, racerBrake;
};
static_assert(offsetof(SuspensionStepWheel, counter) == 0xb0);
static_assert(offsetof(SuspensionStepWheel, wordD0) == 0xd0);
static_assert(offsetof(SuspensionStepWheel, simpleSlip) == 0x118);
static_assert(offsetof(SuspensionStepWheel, racerBrake) == 0x13c);
typedef SuspensionStepWheel* SuspensionStepWheelPointer __attribute__((may_alias));
void SpendWheelCounter(SuspensionStepWheel&, float amount);
void BeginSimpleWheelFrame(SuspensionStepWheel&, unsigned slip, unsigned lateral, unsigned traction);
void BeginRacerWheelFrame(SuspensionStepWheel&, unsigned slip, unsigned lateral, unsigned traction,
                          unsigned brake);

// These interfaces expose owner queries only. Numeric state gathering, centre
// placement, tyre initialization, drive, contact forces and stabilization are
// direct calls to their gameplay implementations.
struct RacerStepOwner {
    virtual ~RacerStepOwner() = default;
    virtual const float* Tuning() = 0;
    virtual bool Airborne() = 0;
    virtual math::Calculation Lift() = 0;
};
struct SimpleStepOwner {
    virtual ~SimpleStepOwner() = default;
    virtual bool Enabled() = 0;
    virtual const float* Size() = 0;
    virtual math::Calculation Height() = 0;
    virtual math::Calculation Grade() = 0;
};
struct SplineStepControls {
    virtual ~SplineStepControls() = default;
    virtual void Brake(float) = 0;
    virtual void First(float) = 0;
    virtual void Second(float) = 0;
};
struct RacerSuspensionStepContext {
    Chassis* chassis;
    RacerStepOwner* volatile owner;
    void* volatile required;
    RigidBodyDynamics* volatile body;
    RacerDriveTorque* drive;
    RacerWheelSuspension* forces;
    ChassisJumpStabilizer* jump;
    SuspensionStepWheelPointer volatile* wheels;
    // The original shared cells are F8 (drift charge), 108 (drift fraction),
    // 1A4 (impact countdown), and 1A8/1AC (wall-steering state).
    ChassisStateScalar& airTime;
    const volatile float& heightInput;
    volatile float& countdown;
    volatile unsigned& resetFirst;
    volatile unsigned& resetSecond;
    void SimulateStep(ChassisStateScalar&);
};
struct SimpleSuspensionStepContext {
    Chassis* chassis;
    SimpleStepOwner* volatile owner;
    void* volatile required;
    void* volatile body;
    void* volatile frame;
    void* volatile tuning;
    SimpleDriveTorque* drive;
    SimpleWheelSuspension* forces;
    ChassisJumpStabilizer* jump;
    SuspensionStepWheelPointer volatile* wheels;
    // This is the force owner's loadedWheels cell, not a copied count.
    volatile unsigned& wheelCount;
    volatile unsigned& resetWord;
    ChassisStateScalar& airborneTimer;
    ChassisStateScalar& restTimer;
    void SimulateStep(ChassisStateScalar&);
};
struct SplineSuspensionStepContext {
    Chassis* chassis;
    SuspensionSpline* forces;
    SplineStepControls* volatile controls;
    void* volatile requiredFirst;
    void* volatile requiredSecond;
    const volatile float* volatile settingsLimit;
    const volatile float* aeroShare;
    SuspensionStepWheelPointer volatile* wheels;
    ChassisStateScalar& settledTimer;
    ChassisStateScalar& sourceScale;
    volatile unsigned char& frontMode;
    volatile unsigned char& rearMode;
    void SimulateStep(ChassisStateScalar&);
};
} // namespace nfs::car
