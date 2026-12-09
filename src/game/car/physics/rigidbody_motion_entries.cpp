#include "game/car/physics/rigidbody_motion.h"

#if defined(__i386__)
#include "core/hook.h"
#endif
#if defined(__i386__)
#include "game/attrib/legacy/behavior.h"
#endif
#include "game/car/physics/body_vector_words.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/vehicle_grid.h"

#include <cstdint>

namespace nfs::math {
template <unsigned Row, bool Transposed>
void MatrixToQuaternion(const float* matrix, float* result);
}

namespace nfs::car {
namespace {

// Borrowed state face; the first four words of its state are the quaternion.
struct __attribute__((may_alias)) RigidBodyOrientationFace {
    unsigned char unknown_00[offsetof(RigidBody, state) - offsetof(RigidBody, articulationSecondaryTable)];
    RigidBodyState** state;
};
static_assert(offsetof(RigidBodyOrientationFace, state) == offsetof(RigidBody, state) - offsetof(RigidBody, articulationSecondaryTable));

// The collision face has the same state handle as the primary motion
// face, eight bytes closer to its incoming ECX.
struct __attribute__((may_alias)) RigidBodyAccumulatorFace {
    unsigned char unknown_00[offsetof(RigidBody, state) - offsetof(RigidBody, collisionTable)];
    RigidBodyState** state;
};
static_assert(offsetof(RigidBodyAccumulatorFace, state) == offsetof(RigidBody, state) - offsetof(RigidBody, collisionTable));
static_assert(offsetof(RigidBody, state) - offsetof(RigidBody, collisionTable) ==
              offsetof(RigidBodyAccumulatorFace, state));

struct __attribute__((may_alias)) RigidBodyGravityRecord {
    unsigned char unknown_00[0xf0];
    float gravity;
};
struct __attribute__((may_alias)) RigidBodyGravityFace {
    unsigned char unknown_00[offsetof(RigidBody, collisionPolicy) - offsetof(RigidBody, collisionTable)];
    const RigidBodyGravityRecord* record;
};
static_assert(offsetof(RigidBodyGravityFace, record) == offsetof(RigidBody, collisionPolicy) - offsetof(RigidBody, collisionTable));
static_assert(offsetof(RigidBodyGravityRecord, gravity) == 0xf0);

float NFS_THISCALL ReadRigidBodyGravity(const RigidBodyGravityFace* face) {
    return face->record->gravity;
}

}  // namespace

void NFS_THISCALL SetStateOrientation(RigidBodyOrientationFace* face, const float* matrix) {
    math::MatrixToQuaternion<4u, false>(matrix, (*face->state)->orientationQuaternion);
}
RigidBodyMotionState* NFS_THISCALL ReadRigidBodyOrientationStorage(const RigidBodyMotion* face) {
    static_assert(offsetof(RigidBodyMotion, state) == 12 * sizeof(void*));
    static_assert(offsetof(RigidBodyMotionState, orientation) == 0);
    return *face->state;
}

unsigned NFS_THISCALL SetRigidBodyForce(RigidBodyAccumulatorFace* face,
                                          const unsigned* force) {
    return WriteBodyVectorWords(ReadCurrentBodyState(face->state).accumulatedForce, force);
}

unsigned NFS_THISCALL SetRigidBodyMoment(RigidBodyAccumulatorFace* face,
                                           const unsigned* moment) {
    return WriteBodyVectorWords(ReadCurrentBodyState(face->state).accumulatedMoment, moment);
}

unsigned NFS_THISCALL SetRigidBodyPosition(RigidBodyMotion* motion,
                                             const unsigned* position) {
    return WriteBodyVectorWords(ReadCurrentBodyState(motion->state).position, position);
}

unsigned NFS_THISCALL SetRigidBodyVelocity(RigidBodyMotion* motion,
                                             const unsigned* velocity) {
    return WriteBodyVectorWords(ReadCurrentBodyState(motion->state).velocity, velocity);
}

unsigned NFS_THISCALL SetRigidBodyAngularVelocity(RigidBodyMotion* motion,
                                                    const unsigned* velocity) {
    return WriteBodyVectorWords(ReadCurrentBodyState(motion->state).angularVelocity, velocity);
}

#if defined(__i386__)
template <auto Setter>
__attribute__((naked, noipa))
unsigned NFS_THISCALL SetRigidBodyMotionFromSecondary(
    [[maybe_unused]] void* face, [[maybe_unused]] const unsigned* vector) {
    asm volatile("subl $0x18, %%ecx\n\tjmp %P0"
                 : : "i"(Setter) : "memory");
}

#endif

void* NFS_THISCALL RigidBodyCenterOfGravityStorage(RigidBodyMotion* motion) {
    return &motion->dimensions[2];
}

void* NFS_THISCALL RigidBodyGroundNormalStorage(RigidBodyMotion* motion) {
    return motion->worldTensor + 0x38;
}

void* NFS_THISCALL GetRigidBodyMotionOwner(const RigidBodyMotion* motion) {
#if defined(__i386__)
    static_assert(offsetof(RigidBody, motionTable) ==
                  offsetof(attrib::Behavior, sourceInterface) + 0x14);
    const auto address = reinterpret_cast<std::uintptr_t>(motion) -
                         offsetof(RigidBody, motionTable);
    return reinterpret_cast<const attrib::Behavior*>(address)->sourceInterface;
#else
    const auto* body = reinterpret_cast<const RigidBody*>(
        reinterpret_cast<const unsigned char*>(motion) - offsetof(RigidBody, motionTable));
    return body->simable;
#endif
}

void* NFS_THISCALL RigidBody_GetDimension(const void* self, void* output) {
    return static_cast<const RigidBodyMotion*>(self)->CopyDimensions(output);
}
math::Calculation NFS_THISCALL GetSpeed_6711b0(void* self) {
    return static_cast<RigidBodyMotion*>(self)->Speed();
}
math::Calculation NFS_THISCALL SpeedXZ_6711f0(void* self) {
    return static_cast<RigidBodyMotion*>(self)->HorizontalSpeed();
}
void NFS_THISCALL CopySixteenOut_6712a0(const void* self, void* output) {
    static_cast<const RigidBodyMotion*>(self)->CopyTransform(output);
}
void NFS_THISCALL SetOrientation_696d90(void* self, const float* matrix) {
    static_cast<RigidBodyMotion*>(self)->SetOrientation(matrix);
}
void NFS_THISCALL SetOrientation_696e00(void* self, const unsigned* quaternion) {
    static_cast<RigidBodyMotion*>(self)->SetOrientation(quaternion);
}
void NFS_THISCALL ConvertLocalToWorld_697570(void* self, float* vector,
                                           unsigned char translate) {
    static_cast<RigidBodyMotion*>(self)->TransformLocalVectorArgument(vector, translate);
}
}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x00670df0, nfs::car::GetRigidBodyMotionOwner);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670df0, nfs::car::GetRigidBodyMotionOwner);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00670e50, nfs::car::RigidBody_GetDimension);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670e50, nfs::car::RigidBody_GetDimension);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x006711b0, nfs::car::GetSpeed_6711b0);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x006711b0, nfs::car::GetSpeed_6711b0);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x006711f0, nfs::car::SpeedXZ_6711f0);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x006711f0, nfs::car::SpeedXZ_6711f0);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x006712a0, nfs::car::CopySixteenOut_6712a0);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x006712a0, nfs::car::CopySixteenOut_6712a0);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00696d90, nfs::car::SetOrientation_696d90);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00696d90, nfs::car::SetOrientation_696d90);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00696e00, nfs::car::SetOrientation_696e00);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00696e00, nfs::car::SetOrientation_696e00);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x0069a0a0, nfs::car::SetStateOrientation);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x0069a0a0, nfs::car::SetStateOrientation);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00697570, nfs::car::ConvertLocalToWorld_697570);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00697570, nfs::car::ConvertLocalToWorld_697570);
#endif

namespace nfs::car {

void* NFS_THISCALL CopyRigidBodyDimensionsFromInterface(const void* face, void* output) {
    return RigidBody_GetDimension(static_cast<const char*>(face) - 0x08, output);
}

void NFS_THISCALL SetRigidBodyOrientationFromInterface(void* face, const unsigned* quaternion) {
    SetOrientation_696e00(static_cast<char*>(face) - (offsetof(RigidBody, articulationSecondaryTable) - offsetof(RigidBody, motionTable)), quaternion);
}

}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x00670ec0, nfs::car::CopyRigidBodyDimensionsFromInterface);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670ec0, nfs::car::CopyRigidBodyDimensionsFromInterface);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00670f10, nfs::car::SetRigidBodyOrientationFromInterface);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670f10, nfs::car::SetRigidBodyOrientationFromInterface);
#endif

#if defined(__i386__)
NFS_BIND_CODE(0x00670dd0, nfs::car::ReadRigidBodyGravity);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670dd0, nfs::car::ReadRigidBodyGravity);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00671320, nfs::car::ReadRigidBodyOrientationStorage);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00671320, nfs::car::ReadRigidBodyOrientationStorage);
#endif

#if defined(__i386__)
NFS_BIND_CODE(0x00671040, nfs::car::SetRigidBodyForce);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00671040, nfs::car::SetRigidBodyForce);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00671080, nfs::car::SetRigidBodyMoment);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00671080, nfs::car::SetRigidBodyMoment);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00696fb0, nfs::car::SetRigidBodyPosition);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00696fb0, nfs::car::SetRigidBodyPosition);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00696fd0, nfs::car::SetRigidBodyVelocity);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00696fd0, nfs::car::SetRigidBodyVelocity);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00696ff0, nfs::car::SetRigidBodyAngularVelocity);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00696ff0, nfs::car::SetRigidBodyAngularVelocity);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00670ee0, nfs::car::SetRigidBodyMotionFromSecondary<&nfs::car::SetRigidBodyPosition>);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670ee0, nfs::car::SetRigidBodyMotionFromSecondary<&nfs::car::SetRigidBodyPosition>);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00670ef0, nfs::car::SetRigidBodyMotionFromSecondary<&nfs::car::SetRigidBodyAngularVelocity>);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670ef0, nfs::car::SetRigidBodyMotionFromSecondary<&nfs::car::SetRigidBodyAngularVelocity>);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00670f00, nfs::car::SetRigidBodyMotionFromSecondary<&nfs::car::SetRigidBodyVelocity>);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670f00, nfs::car::SetRigidBodyMotionFromSecondary<&nfs::car::SetRigidBodyVelocity>);
#endif

#if defined(__i386__)
NFS_BIND_CODE(0x00670db0, nfs::car::RigidBodyCenterOfGravityStorage);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670db0, nfs::car::RigidBodyCenterOfGravityStorage);
#endif
#if defined(__i386__)
NFS_BIND_CODE(0x00670dc0, nfs::car::RigidBodyGroundNormalStorage);
#endif
#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x00670dc0, nfs::car::RigidBodyGroundNormalStorage);
#endif
