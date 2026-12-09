#pragma once

#include <cstddef>
#include "game/math/calculation.h"
#include "core/original.h"

namespace nfs::car {
struct RigidBodyPointArguments;

// The motion interface lives at +0x48 of RigidBody. These views describe
// only the fields observed by its motion operations, not a second owner.
struct __attribute__((may_alias)) RigidBodyMotionState {
    unsigned orientation[4];
    float position[3];
    unsigned char unknown_1c[4];
    float velocity[3];
    unsigned char unknown_2c[4];
    float angularVelocity[3];
    unsigned char unknown_3c[4];
    unsigned char tensorSource[0x30];
    unsigned transform[16];
};

struct __attribute__((may_alias)) RigidBodyMotion {
    unsigned char unknown_00[12 * sizeof(void*)];
    RigidBodyMotionState** state;
    unsigned char unknown_34[0x10 + sizeof(void*)];
    unsigned char worldTensor[0x30];
    unsigned char unknown_78[0x20];
    unsigned dimensions[3];
    unsigned char unknown_a4[2 * sizeof(void*) - 4];
    float pivotOffset[3];

    void* CopyDimensions(void* output) const;
    math::Calculation Speed() const;
    math::Calculation HorizontalSpeed() const;
    void CopyTransform(void* output) const;
    void SetOrientation(const float* matrix);
    void SetOrientation(const unsigned* quaternion);
    void TransformLocalVector(float* vector, unsigned char translate) const;

    void GetPointVelocity(const float* point, float* output) const;
    void TransformWorldPoint(float* point, unsigned char subtractOrigin) const;
    static void NFS_THISCALL GetPointVelocityEntry(void*, const float*, float*);
    static void NFS_THISCALL TransformWorldPointEntry(void*, float*, unsigned char);

private:
    void GetPointVelocityIncoming(const RigidBodyPointArguments&) const;
    void TransformWorldPointIncoming(const RigidBodyPointArguments&) const;
    static void PublishPointVelocity(const volatile RigidBodyMotionState&,
        float dx, math::Calculation dy, math::Calculation dz, volatile float* output);
    friend void RigidBodyPointVelocityBorrowed(
        const RigidBodyMotion*, const RigidBodyPointArguments*);
    friend void RigidBodyWorldPointBorrowed(
        const RigidBodyMotion*, const RigidBodyPointArguments*);
    void TransformLocalVectorArgument(float* vector,
                                      const unsigned char& translate) const;
    friend void NFS_THISCALL ConvertLocalToWorld_697570(
        void*, float*, unsigned char);
};

static_assert(offsetof(RigidBodyMotionState, position) == 0x10);
static_assert(offsetof(RigidBodyMotionState, velocity) == 0x20);
static_assert(offsetof(RigidBodyMotionState, angularVelocity) == 0x30);
static_assert(offsetof(RigidBodyMotionState, tensorSource) == 0x40);
static_assert(offsetof(RigidBodyMotionState, transform) == 0x70);
static_assert(sizeof(RigidBodyMotionState) == 0xb0);
#if defined(__i386__)
static_assert(offsetof(RigidBodyMotion, state) == 0x30);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyMotion, worldTensor) == 0x48);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyMotion, dimensions) == 0x98);
#endif

#if defined(__i386__)
static_assert(offsetof(RigidBodyMotion, pivotOffset) == 0xa8);
#endif
}  // namespace nfs::car
