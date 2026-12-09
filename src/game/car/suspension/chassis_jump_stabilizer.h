#pragma once
#include "game/car/suspension/chassis_state_values.h"
namespace nfs::car {
struct Chassis;
struct ChassisState;
struct JumpStabilizerPose {
    virtual ~JumpStabilizerPose() = default;
    virtual const float* Axis() = 0;
    virtual bool Blocked() = 0;
};
// Borrowed control state of 6A8F40. The sink is the actual Chassis body.
struct ChassisJumpStabilizer {
    Chassis* chassis;
    JumpStabilizerPose* volatile pose;
    ChassisStateScalar elapsed, maximumDown;
    void Update(ChassisState&);
};
} // namespace nfs::car
