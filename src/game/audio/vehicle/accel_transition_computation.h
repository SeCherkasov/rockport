#pragma once
#include "game/audio/controllers/physics_sound_computation.h"
#include "game/audio/curves/interpolation_line.h"
namespace nfs::audio {
enum class AccelTransitionState : unsigned {
    Inactive, Acceleration, IdleRise, IdleSettle, Release
};
struct AccelTransitionIdleRecord {
    int riseMilliseconds, settleMilliseconds;
    unsigned rpmOffset;
    float gain;
};
struct AccelTransitionSource {
    PhysicsSoundOutput* car;
    const PhysicsSoundTelemetry* telemetry;
    float mixerSlip;
    int ownerKind, vehicleKind;
    unsigned char engineBusy;
};
// These references are the actual ShiftSoundController state and request bytes.
struct AccelTransitionShift {
    const int* state;
    unsigned char* acceleration;
    unsigned char* engineOff;
};
class AccelTransitionServices {
public:
    virtual int ReleaseMilliseconds() = 0;
    virtual math::Calculation MixerRpm() = 0;
    virtual bool CinematicActive() = 0;
    virtual ~AccelTransitionServices() = default;
};
struct AccelTransitionRuntime {
    AccelTransitionSource* source;
    AccelTransitionShift shifting;
    InterpolationLine rpm, gain, torque;
    AccelTransitionState state;
    float lastBeginTime;
    unsigned char grounded, wasGrounded, transient;
    const AccelTransitionIdleRecord* idle;
    const float* clock;
    AccelTransitionServices* services;
};
struct EngineSoundStateSource;
void BindAccelerationTransition(AccelTransitionRuntime&, EngineSoundStateSource&);
void BeginAccelerationTransition(AccelTransitionRuntime&);
void BeginIdleTransition(AccelTransitionRuntime&);
bool CanBeginAccelerationTransition(const AccelTransitionRuntime&);
bool CanBeginIdleTransition(AccelTransitionRuntime&);
bool CanPlayTransitionEngineOff(const AccelTransitionRuntime&);
void UpdateTransitionRpm(AccelTransitionRuntime&, unsigned step);
void UpdateTransitionTorque(AccelTransitionRuntime&, unsigned step);
void AdvanceAccelerationTransitions(AccelTransitionRuntime&, volatile unsigned& argument);
void UpdateAccelerationTransition(AccelTransitionRuntime&, const volatile unsigned& step);
}
