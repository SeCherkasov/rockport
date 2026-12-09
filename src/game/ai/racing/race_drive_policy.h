#pragma once
#include "game/math/calculation.h"

namespace nfs::ai {
struct RaceDriveState {
    volatile float& speedLimit;
    volatile float& potentialSpeed;
    volatile float& lastAcceleration;
    volatile float& lastSpeed;
    volatile float& unstageTime;
    volatile float& nosTime;
    volatile unsigned char& turningAround;
    volatile unsigned& driveSpeedWord;
};
struct RaceDriveFrame {
    unsigned char stop, drag, staging;
    const float* carPosition;
    const float* navPosition;
    const float* occluded;
    float skill, speed, potentialAcceleration;
    unsigned char wasNos;
};
struct RaceDriveTuning {
    float unstageSpeed, stagingConversion, stagingBase, turnSpeed;
    float cooldownSlope, nosFraction;
};
// All providers are required. The runtime owns interface resolution; this
// consumer owns the decisions and the order of the live driver commands.
struct RaceDriveSource {
    void* context;
    math::Calculation (*skill)(void*);
    math::Calculation (*potentialSpeed)(void*, float curvature, float skill, unsigned char drag);
    math::Calculation (*vehicleSpeed)(void*);
    math::Calculation (*capacity)(void*);
    unsigned char (*inputNos)(void*);
    math::Calculation (*potentialAcceleration)(void*, float speed, float skill, unsigned char nos,
                                               unsigned char drag);
    math::Calculation (*bodySpeed)(void*);
    bool (*engaged)(void*);
    const float* (*forward)(void*);
    const float* (*turnPosition)(void*);
    void (*target)(void*, const float*);
    void (*speed)(void*, unsigned);
    math::Calculation (*potentialNos)(void*, float speed, unsigned char nos, float skill);
    bool (*disablesNos)(void*);
    math::Calculation (*nosScale)(void*, float skill);
    unsigned char (*speedTrap)(void*, float speed, float skill, float potential, unsigned char nos);
    bool (*occluded)(void*);
    void* (*captureInput)(void*);
    void (*nos)(void* capturedInput, unsigned);
    void (*mode)(void*, unsigned);
};
void EvaluateRaceDrive(RaceDriveFrame&, float curvature, RaceDriveState&, const RaceDriveSource&);
void PublishRaceDrive(RaceDriveFrame&, const volatile float& elapsed, RaceDriveState&, const RaceDriveSource&,
                      const RaceDriveTuning&);
float MeasureRaceAcceleration(RaceDriveState&, float speed, float potential, const volatile float& elapsed);
void RampRaceSpeed(RaceDriveState&, float skill, float acceleration, float potential,
                   const volatile float& elapsed);
void LimitRaceSpeed(RaceDriveState&, float speed, const volatile float& elapsed, unsigned char staging,
                    float unstageSpeed);
} // namespace nfs::ai
