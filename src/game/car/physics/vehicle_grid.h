#pragma once

#include <cstddef>
#if defined(__i386__)
#include "game/physics/broadphase/sweep.h"
#else
namespace nfs::physics { struct SweepBox; }
#endif

namespace nfs::car {

// Static broadphase cells use the same format as dynamically allocated AI boxes.
class VehicleGrid {
public:
    static physics::SweepBox* Attach(unsigned index, void* owner,
                                     const float* position, float radius);
};

// Observed prefix of the rigid-body record used by broadphase updates.
struct __attribute__((may_alias)) RigidBodyState {
    union {
        unsigned orientation[4];
        float orientationQuaternion[4];
        unsigned char unknown_00[0x10];
    };
    float position[3];
    unsigned char collisionFlags;
    unsigned char participationFlags;
    unsigned short status;
    union { unsigned velocity[3]; float linearVelocity[3]; };
    union { unsigned massWord; float mass; };
    union { unsigned angularVelocity[3]; float angularRate[3]; };
    float inverseMass;
    unsigned referenceVector[3];
    unsigned char unknown_4c[4];
    union { unsigned force[3]; float accumulatedForce[3]; };
    unsigned char unknown_5c;
    unsigned char modelingState;
    unsigned char gridIndex;
    unsigned char unknown_5f;
    union { unsigned moment[3]; float accumulatedMoment[3]; };
    float radius;
    union { unsigned transform[16]; float basis[16]; };
};
static_assert(offsetof(RigidBodyState, position) == 0x10);
static_assert(offsetof(RigidBodyState, linearVelocity) == 0x20);
static_assert(offsetof(RigidBodyState, orientationQuaternion) == 0);
static_assert(offsetof(RigidBodyState, angularRate) == 0x30);
static_assert(offsetof(RigidBodyState, collisionFlags) == 0x1c);
static_assert(offsetof(RigidBodyState, participationFlags) == 0x1d);
static_assert(offsetof(RigidBodyState, referenceVector) == 0x40);
static_assert(offsetof(RigidBodyState, modelingState) == 0x5d);
static_assert(offsetof(RigidBodyState, gridIndex) == 0x5e);
static_assert(offsetof(RigidBodyState, mass) == 0x2c);
static_assert(offsetof(RigidBodyState, inverseMass) == 0x3c);
static_assert(offsetof(RigidBodyState, force) == 0x50);
static_assert(offsetof(RigidBodyState, accumulatedForce) == 0x50);
static_assert(offsetof(RigidBodyState, moment) == 0x60);
static_assert(offsetof(RigidBodyState, accumulatedMoment) == 0x60);
static_assert(offsetof(RigidBodyState, transform) == 0x70);
static_assert(offsetof(RigidBodyState, basis) == 0x70);

}  // namespace nfs::car
