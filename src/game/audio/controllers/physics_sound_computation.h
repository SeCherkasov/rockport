#pragma once
#include "game/math/calculation.h"
#include "game/math/sampling/average.h"
#include "game/audio/curves/envelope_profiles.h"
#include <cstdint>

namespace nfs::audio {
// Borrowed vehicle telemetry and the live sound-source publication. Object
// lookup/ownership belongs to the runtime binding; all numeric stages use these
// same fields directly, including the outputs consumed by engine sound.
struct PhysicsSoundTelemetry {
    float velocity[3];
    float physicalSlip;
    float wheelSample;
    float torque;
    unsigned surface;
    int wheelMode;
    bool grounded[4];
};
struct PhysicsSoundOutput {
    unsigned clock;
    float torque;
    float rpm;
    unsigned char sliding;
    unsigned surface;
    float slip;
    int gear;
};
struct PhysicsSoundRuntime;
class PhysicsSoundScriptServices {
public:
    virtual bool CinematicActive() = 0;
    virtual bool CinematicFeedAvailable() = 0;
    virtual math::Calculation CinematicPosition() = 0;
    virtual bool OverrideEnabled() = 0;
    virtual EnvelopeProfile RequestedEnvelope(unsigned selector) = 0;
    virtual int VehicleScriptIndex() = 0;
    // Return an empty profile when the NIS manager is disabled or has <=1 point.
    virtual EnvelopeProfile VehicleEnvelope(int index) = 0;
    virtual bool Countdown(math::Calculation& reading) = 0;
    virtual ~PhysicsSoundScriptServices() = default;
};
class PhysicsSoundServices {
public:
    virtual PhysicsSoundTelemetry& Telemetry() = 0;
    virtual PhysicsSoundOutput& Output() = 0;
    virtual int OwnerKind() = 0;
    virtual const void* TorqueSpline() = 0;
    virtual PhysicsSoundScriptServices& Scripts() = 0;
    virtual ~PhysicsSoundServices() = default;
};
struct PhysicsSoundRuntime {
    PhysicsSoundServices* services;
    int* measures;
    float torqueLevel;
    float followedSlip;
    float slip;
    float previousSlip;
    float previousWheelSample;
    math::Average wheelAverage;
    float slipTimer;
    unsigned char sliding;
    unsigned slideStoppedAt;
    unsigned slideStartedAt;
    unsigned surface;
    unsigned previousSurface;
    const void* torqueSpline;
    unsigned char scriptRequested;
    unsigned scriptSelector;
    int scriptIndex;
    int scriptState;
    float scriptPosition;
    int scriptIntervals;
    const EnvelopePoint* scriptTable;
    float scriptRpm;
    float scriptSlip;
};
void UpdatePhysicsSound(PhysicsSoundRuntime&, volatile unsigned& stepWord);
int PackPhysicsSoundMeasures(PhysicsSoundRuntime&);
math::Calculation PhysicsSoundVelocityMph(const PhysicsSoundTelemetry&);
void StepPhysicsSoundScript(PhysicsSoundRuntime&, float placed, float step);
}
