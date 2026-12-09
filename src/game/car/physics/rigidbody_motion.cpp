#include "game/math/calculation.h"
#include "game/math/vectors/vector_operations.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/physics/rigidbody_motion.h"
#include "game/car/physics/inertia_tensor.h"

#include "core/fill.h"
#include "game/math/legacy/rawmath.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using QuaternionFromMatrix = void(const float*, void*);
}

void* RigidBodyMotion::CopyDimensions(void* output) const {
    const auto* const fields = static_cast<const volatile RigidBodyMotion*>(this);
    auto* const destination = static_cast<volatile RawWord*>(output);
    destination[0] = fields->dimensions[0];
    destination[1] = fields->dimensions[1];
    destination[2] = fields->dimensions[2];
    return output;
}

math::Calculation RigidBodyMotion::Speed() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {

    auto* const record = *static_cast<const volatile RigidBodyMotion*>(this)->state;
    const auto* const fields = static_cast<const volatile RigidBodyMotionState*>(record);
    const Real z = fields->velocity[2];
    const Real y = fields->velocity[1];
    const Real x = fields->velocity[0];
    volatile float squared = x * x + y * y + z * z;
    return math::SquareRootRaw(squared);

    });
}

math::Calculation RigidBodyMotion::HorizontalSpeed() const {

#if defined(__i386__)
    const void* self = this;
    unsigned squared;
    long double result;
    // Keep the original lower-x87-stack contract and its four-entry peak.
    asm volatile(
        "movl 0x30(%%ecx), %%eax\n\t"
        "movl (%%eax), %%eax\n\t"
        "flds 0x28(%%eax)\n\t"
        "addl $0x20, %%eax\n\t"
        "flds (%%eax)\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps %[squared]\n\t"
        "movl %[squared], %%ecx\n\t"
        "fstp %%st(0)\n\t"
        "pushl %%ecx\n\t"
        "fstp %%st(0)\n\t"
        "call " NFS_ASM_CODE(6053504) "\n\t"
        "addl $4, %%esp"
        : "=t" (result), [squared] "=m" (squared), "+c" (self)
        :
        : "eax", "st(1)", "st(2)", "st(3)", "cc", "memory");
    return result;
#else
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto* const record = *static_cast<const volatile RigidBodyMotion*>(this)->state;
        const auto* const fields = static_cast<const volatile RigidBodyMotionState*>(record);
        const Real z = fields->velocity[2], x = fields->velocity[0];
        volatile float squared = x * x + z * z;
        return static_cast<Real>(math::SquareRootRaw(squared));
    });
#endif
}

void RigidBodyMotion::CopyTransform(void* output) const {
    const auto* const record = *static_cast<const volatile RigidBodyMotion*>(this)->state;
    CopyWords(output, record->transform, 16);
}

void RigidBodyMotion::SetOrientation(const float* matrix) {
    auto* const record = *static_cast<volatile RigidBodyMotion*>(this)->state;
#if defined(__i386__)
    CodeAt<QuaternionFromMatrix>(0x005d06a0u)(matrix, record->orientation);
#else
    math::MatrixToQuaternion<4u, false>(matrix, reinterpret_cast<float*>(record->orientation));
#endif
    CopyWords(record->transform, matrix, 16);
    auto* const fields = static_cast<volatile RigidBodyMotionState*>(record);
    fields->transform[12] = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(0);
    fields->transform[13] = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(1);
    fields->transform[14] = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(2);
    fields->transform[15] = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(3);
    reinterpret_cast<const InertiaTensor*>(record->tensorSource)
        ->BuildWorldInverse(record->transform, reinterpret_cast<float*>(worldTensor));
}

void RigidBodyMotion::SetOrientation(const unsigned* quaternion) {
    auto* const record = *static_cast<volatile RigidBodyMotion*>(this)->state;
    auto* const fields = static_cast<volatile RigidBodyMotionState*>(record);
    const auto* const source = reinterpret_cast<const volatile RawWord*>(quaternion);
    fields->orientation[0] = source[0];
    fields->orientation[1] = source[1];
    fields->orientation[2] = source[2];
    fields->orientation[3] = source[3];
    reinterpret_cast<const math::Quaternion*>(record->orientation)->WriteAffine(
        *reinterpret_cast<math::Matrix4*>(record->transform));
    reinterpret_cast<const InertiaTensor*>(record->tensorSource)
        ->BuildWorldInverse(record->transform, reinterpret_cast<float*>(worldTensor));
}

void RigidBodyMotion::TransformLocalVector(float* vector,
                                          unsigned char translate) const {
    TransformLocalVectorArgument(vector, translate);
}

void RigidBodyMotion::TransformLocalVectorArgument(float* vector,
    const unsigned char& translate) const {
    return math::WithPrecision([&]<class Real>() -> void {

    const auto* const fields = static_cast<const volatile RigidBodyMotion*>(this);
    auto* const record = *fields->state;
    reinterpret_cast<const math::Matrix4*>(record->transform)->Rotate(vector, vector);
    if (static_cast<const volatile unsigned char&>(translate) == 0) return;
    const auto* const current = static_cast<const volatile RigidBodyMotionState*>(*fields->state);
    volatile float* const result = vector;
    result[0] = static_cast<float>(static_cast<Real>(current->position[0]) + result[0]);
    result[1] = static_cast<float>(static_cast<Real>(current->position[1]) + result[1]);
    result[2] = static_cast<float>(static_cast<Real>(current->position[2]) + result[2]);

    });
}

}  // namespace nfs::car
