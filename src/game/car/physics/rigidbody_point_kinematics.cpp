#include "game/car/physics/rigidbody_motion.h"

#if defined(__i386__)
#include "core/hook.h"
#endif
#include "game/math/transforms/transform.h"

namespace nfs::car {
namespace {
using RawWord = unsigned __attribute__((may_alias));

RigidBodyMotionState* ReadMotionState(const volatile RigidBodyMotion& fields) {
    RigidBodyMotionState** const link = fields.state;
    return *reinterpret_cast<RigidBodyMotionState* const volatile*>(link);
}

// These barriers materialize the native wide intermediates before a later
// aliased memory observation or publication; they do not round to F32.
template<class Real> void HoldWide(Real& value) {
#if defined(__i386__)
    asm volatile("" : "+t"(value) :: "memory");
#else
    asm volatile("" : "+x"(value) :: "memory");
#endif
}
}  // namespace

// A borrowed view of the two original incoming words. The second word is
// either an output address or a flag whose low byte alone is observed.
struct __attribute__((may_alias)) RigidBodyPointArguments {
    const float* volatile point;
    union {
        float* volatile output;
        volatile unsigned flag;
    };
};
static_assert(sizeof(RigidBodyPointArguments) == 2 * sizeof(void*));
static_assert(offsetof(RigidBodyPointArguments, output) == sizeof(void*));

void RigidBodyMotion::GetPointVelocity(const float* point, float* output) const {
    RigidBodyPointArguments arguments{point, {output}};
    GetPointVelocityIncoming(arguments);
}

void RigidBodyMotion::GetPointVelocityIncoming(
    const RigidBodyPointArguments& actual) const {
    return math::WithPrecision([&]<class Real>() -> void {

    const auto* const fields = static_cast<const volatile RigidBodyMotion*>(this);
    RigidBodyMotionState* record = ReadMotionState(*fields);
    asm volatile("" : "+r"(record) :: "memory");

    // The original holds this record across rotation of the body's pivot.
    float rotated[3];
    reinterpret_cast<const math::Matrix4*>(record->transform)->Rotate(pivotOffset, rotated);
    const auto& state = *static_cast<const volatile RigidBodyMotionState*>(record);
    Real centerX = static_cast<Real>(rotated[0]) + state.position[0];
    HoldWide(centerX);
    const volatile float* point = actual.point;
    asm volatile("" : "+r"(point) :: "memory");
    Real centerY = static_cast<Real>(rotated[1]) + state.position[1];
    HoldWide(centerY);
    volatile float centerZ = static_cast<float>(
        static_cast<Real>(rotated[2]) + state.position[2]);

    // X displacement is rounded, Y remains wide, and Z subtracts the rounded
    // center. The output word is fetched only after the final point read.
    volatile float dx = static_cast<float>(
        static_cast<Real>(point[0]) - centerX);
    Real dy = static_cast<Real>(point[1]) - centerY;
    HoldWide(dy);
    Real pointZ = point[2];
    HoldWide(pointZ);
    volatile float* output = actual.output;
    asm volatile("" : "+r"(output) :: "memory");
    Real dz = pointZ - centerZ;
    HoldWide(dz);
    PublishPointVelocity(state, dx, dy, dz, output);

    });
}

void RigidBodyMotion::PublishPointVelocity(
    const volatile RigidBodyMotionState& state, float dx,
    math::Calculation inputY, math::Calculation inputZ, volatile float* output) {
    return math::WithPrecision([&]<class Real>() -> void {

    const Real dy = inputY, dz = inputZ;

    Real first = dz * state.angularVelocity[1];
    HoldWide(first);
    Real second = dy * state.angularVelocity[2];
    HoldWide(second);
    volatile float crossX = static_cast<float>(first - second);

    first = static_cast<Real>(dx) * state.angularVelocity[2];
    HoldWide(first);
    second = dz * state.angularVelocity[0];
    HoldWide(second);
    volatile float crossY = static_cast<float>(first - second);

    first = dy * state.angularVelocity[0];
    HoldWide(first);
    second = static_cast<Real>(dx) * state.angularVelocity[1];
    // Both products precede the first output write. The native subtract for
    // Z follows publication of X/Y, including when output aliases the state.
    #if defined(__i386__)
    asm volatile("" : "+t"(first), "+u"(second) :: "memory");
#else
    asm volatile("" : "+x"(first), "+x"(second) :: "memory");
#endif
    auto* const words = reinterpret_cast<volatile RawWord*>(output);
    words[0] = *reinterpret_cast<const volatile RawWord*>(&crossX);
    words[1] = *reinterpret_cast<const volatile RawWord*>(&crossY);
    #if defined(__i386__)
    asm volatile("" : "+t"(first), "+u"(second) :: "memory");
#else
    asm volatile("" : "+x"(first), "+x"(second) :: "memory");
#endif
    volatile float crossZ = static_cast<float>(first - second);
    words[2] = *reinterpret_cast<const volatile RawWord*>(&crossZ);

    // Linear velocity is observed after all three angular outputs and is
    // re-read for each component; it is not captured before an aliasing store.
    output[0] = static_cast<float>(
        static_cast<Real>(state.velocity[0]) + output[0]);
    output[1] = static_cast<float>(
        static_cast<Real>(state.velocity[1]) + output[1]);
    output[2] = static_cast<float>(
        static_cast<Real>(state.velocity[2]) + output[2]);

    });
}

void RigidBodyMotion::TransformWorldPoint(
    float* point, unsigned char subtractOrigin) const {
    RigidBodyPointArguments arguments{point, {nullptr}};
    arguments.flag = subtractOrigin;
    TransformWorldPointIncoming(arguments);
}

void RigidBodyMotion::TransformWorldPointIncoming(
    const RigidBodyPointArguments& actual) const {
    return math::WithPrecision([&]<class Real>() -> void {

    unsigned char subtract = *reinterpret_cast<const volatile unsigned char*>(
        &actual.flag);
    asm volatile("" : "+r"(subtract) :: "memory");
    float* point = const_cast<float*>(actual.point);
    asm volatile("" : "+r"(point) :: "memory");
    const auto* const fields = static_cast<const volatile RigidBodyMotion*>(this);
    if (subtract != 0) {
        const auto* const origin = static_cast<const volatile RigidBodyMotionState*>(
            ReadMotionState(*fields));
        volatile float* const vector = point;
        vector[0] = static_cast<float>(
            static_cast<Real>(vector[0]) - origin->position[0]);
        vector[1] = static_cast<float>(
            static_cast<Real>(vector[1]) - origin->position[1]);
        vector[2] = static_cast<float>(
            static_cast<Real>(vector[2]) - origin->position[2]);
    }
    // The state link is fresh after optional in-place translation.
    RigidBodyMotionState* record = ReadMotionState(*fields);
    asm volatile("" : "+r"(record) :: "memory");
    float basis[16];
    reinterpret_cast<const math::Matrix4*>(record->transform)->TransposeTo(
        *reinterpret_cast<math::Matrix4*>(basis));
    reinterpret_cast<const math::Matrix4*>(basis)->Rotate(point, point);

    });
}

__attribute__((force_align_arg_pointer, noinline, used))
void RigidBodyPointVelocityBorrowed(const RigidBodyMotion* self,
                                  const RigidBodyPointArguments* actual) {
    self->GetPointVelocityIncoming(*actual);
}

__attribute__((force_align_arg_pointer, noinline, used))
void RigidBodyWorldPointBorrowed(const RigidBodyMotion* self,
                               const RigidBodyPointArguments* actual) {
    self->TransformWorldPointIncoming(*actual);
}

#if defined(__i386__)
__attribute__((naked, noipa))
void NFS_THISCALL RigidBodyMotion::GetPointVelocityEntry(
    void*, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&RigidBodyPointVelocityBorrowed) : "memory");
}

__attribute__((naked, noipa))
void NFS_THISCALL RigidBodyMotion::TransformWorldPointEntry(
    void*, float*, unsigned char) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&RigidBodyWorldPointBorrowed) : "memory");
}
#else
void RigidBodyMotion::GetPointVelocityEntry(void* self, const float* point, float* output) {
    static_cast<RigidBodyMotion*>(self)->GetPointVelocity(point, output);
}
void RigidBodyMotion::TransformWorldPointEntry(void* self, float* point, unsigned char subtract) {
    static_cast<RigidBodyMotion*>(self)->TransformWorldPoint(point, subtract);
}
#endif
}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x00697180, nfs::car::RigidBodyMotion::GetPointVelocityEntry);
NFS_DIAGNOSTIC_CODE(0x00697180, nfs::car::RigidBodyMotion::GetPointVelocityEntry);
NFS_BIND_CODE(0x006975c0, nfs::car::RigidBodyMotion::TransformWorldPointEntry);
NFS_DIAGNOSTIC_CODE(0x006975c0, nfs::car::RigidBodyMotion::TransformWorldPointEntry);

#endif
