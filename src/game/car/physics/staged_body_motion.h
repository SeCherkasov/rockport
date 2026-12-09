#pragma once
#include "game/car/physics/rigidbody.h"
#include <cstring>

namespace nfs::car {
// RBVehicle6A7650 after ordinary BeginFrame: hold position X/Z and remove
// body-local linear X/Z and angular Y. Vertical/pitch/roll remain physical.
inline void RestrictStagedBodyMotion(RigidBody& body,const float* previousPosition) {
    auto& state=**body.state;
    float position[3],linear[3],angular[3];
    std::memcpy(position,previousPosition,sizeof position);
    std::memcpy(angular,state.angularRate,sizeof angular);
    std::memcpy(linear,state.linearVelocity,sizeof linear);
    auto& motion=body.Motion();
    motion.TransformWorldPoint(linear,0);
    motion.TransformWorldPoint(angular,0);
    linear[0]=0;linear[2]=0;angular[1]=0;
    position[1]=state.position[1];
    motion.TransformLocalVector(linear,0);
    motion.TransformLocalVector(angular,0);
    std::memcpy(state.position,position,sizeof position);
    std::memcpy(state.angularRate,angular,sizeof angular);
    std::memcpy(state.linearVelocity,linear,sizeof linear);
}
}
