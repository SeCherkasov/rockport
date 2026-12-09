#pragma once

#include "game/math/calculation.h"

namespace nfs::ai {

void AddSteeringSample(float* steer, const float* sample);
void AverageRelativeSteering(float* steer, const float* centre, volatile unsigned& meanY,
                             volatile float& count);
math::Calculation SteeringAngleInTurns(const float* apart, const float* heading, volatile unsigned& cosine);
void CapPursuitSeek(float* seek, const float& speed, const float& maximum);
float MeasurePursuitVector(const float* vector, bool firstComponentFirst);
struct PursuitProjectionTuning {
    float epsilon, threshold, slope;
};
void ProjectPursuitSteering(float* seek, const float* separation, const float* avoid, const float* affinity,
                            float* steer, const PursuitProjectionTuning&);
struct PursuitCurveTuning {
    float minimumSpeed, scale, base, minimum;
};
void SlowPursuitForCurve(float* steer, const float* velocity, float* work, const PursuitCurveTuning&);

} // namespace nfs::ai

namespace nfs::ai {

// Runtime ports retain the ordering of driver commands and the intervening
// position query without imposing a vehicle object layout on native callers.
struct PursuitDriveRuntime {
    void* context;
    void (*desiredSpeed)(void*, float);
    const float* (*position)(void*);
    void (*destination)(void*, const float*);
    void (*mode)(void*, unsigned);
};
void PublishPursuitDrive(float* steer, const PursuitDriveRuntime&);

} // namespace nfs::ai
