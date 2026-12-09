#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::sweep47 {
void NFS_THISCALL RigidBody_Resolve(void*, const float*, const float*);
}
namespace nfs::car {

// Observed state of the dynamics interface at +0x48 of RigidBody.
// The two accumulator ranges are identified by force-at-point (0x6977f0).
struct __attribute__((may_alias)) RigidBodyDynamicsState {
    unsigned char unknown_00[0x10];
    float position[3];
    unsigned char collisionFlags;
    unsigned char unknown_1d[0x33];
    float linearAccumulator[3];
    unsigned char unknown_5c;
    unsigned char modelingState;
    unsigned char unknown_5e[2];
    float angularAccumulator[3];
    unsigned char unknown_6c[4];
    unsigned transform[16];
};

struct __attribute__((may_alias)) RigidBodyDynamics {
    unsigned char unknown_00[12 * sizeof(void*)];
    RigidBodyDynamicsState** state;
    unsigned char unknown_34[0x68 + 3 * sizeof(void*)];
    float centerOffset[3];

    void AddLinearForce(const float* force);
    void AddTorque(const float* torque);
    void AddForceAndTorque(const float* force, const float* torque);
    void AddMomentAt(const float* force, const float* point);
    void AddForceAt(const float* force, const float* point);

private:
    RigidBodyDynamicsState* PrepareRecord();
    void AddLinearForceArgument(const float* const& force);
    void AddTorqueArgument(const float* const& torque);
    void AddForceAndTorqueArguments(const float* const& force,
                                    const float* const& torque);
    void AddAtArguments(const float* const& force, const float* const& point,
                        bool includeLinearForce);
    friend void NFS_THISCALL AddForce_697680(void*, const float*);
    friend void NFS_THISCALL AddTorque_6976c0(void*, const float*);
    friend void NFS_THISCALL AddTorque_697700(void*, const float*, const float*);
    friend void NFS_THISCALL AddForceAt_6977f0(void*, const float*, const float*);
    friend void NFS_THISCALL nfs::sweep47::RigidBody_Resolve(
        void*, const float*, const float*);
};

static_assert(offsetof(RigidBodyDynamicsState, position) == 0x10);
static_assert(offsetof(RigidBodyDynamicsState, collisionFlags) == 0x1c);
static_assert(offsetof(RigidBodyDynamicsState, linearAccumulator) == 0x50);
static_assert(offsetof(RigidBodyDynamicsState, modelingState) == 0x5d);
static_assert(offsetof(RigidBodyDynamicsState, angularAccumulator) == 0x60);
static_assert(offsetof(RigidBodyDynamicsState, transform) == 0x70);
#if defined(__i386__)
static_assert(offsetof(RigidBodyDynamics, state) == 0x30);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyDynamics, centerOffset) == 0xa8);
#endif
}  // namespace nfs::car
