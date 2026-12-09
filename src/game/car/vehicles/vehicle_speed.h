#pragma once

#include "game/math/calculation.h"

namespace nfs::car {
// Live body/part operations used by PVehicle's speed publication. The source
// owns neither the body nor the part and may mutate either during a call.
struct VehicleSpeedSource {
    virtual const float* Forward() = 0;
    virtual void PublishVelocity(float* velocity) = 0;
    virtual math::Calculation Speed() = 0;
    virtual const float* PartForward() = 0;
};

struct VehicleSpeedOutput {
    float& signedSpeed;
    float& absoluteSpeed;
    float& slipAngle;
    float* velocity;
};
void UpdateVehicleSpeed(VehicleSpeedOutput output, VehicleSpeedSource* source);

// Native state contains values only; the source supplies its live interfaces.
struct VehicleSpeedState {
    float signedSpeed;
    float absoluteSpeed;
    float slipAngle;
    float velocity[3];
    void Update(VehicleSpeedSource* source);
};
static_assert(sizeof(VehicleSpeedState) == 24);
}  // namespace nfs::car
