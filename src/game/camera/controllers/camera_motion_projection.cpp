#if defined(__i386__)
#include "game/camera/controllers/camera_motion_projection.h"
#include "core/hook.h"

namespace nfs::math {
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
void* eMulVector(void*, const void*, const void*);
void* eMulVector3(void*, const void*, const void*);
}

namespace nfs::camera {
namespace {
const float* VectorAt(void* state, unsigned offset) {
    return reinterpret_cast<const float*>(static_cast<unsigned char*>(state) + offset);
}
__attribute__((noipa))
void ProjectEyeIncoming(CameraMover* owner, CameraProjectionArguments* actual) {
    CameraMotionProjection(*owner, *actual).Publish(CameraMotionProjection::Channel::Eye);
}
__attribute__((noipa))
void ProjectLookIncoming(CameraMover* owner, CameraProjectionArguments* actual) {
    CameraMotionProjection(*owner, *actual).Publish(CameraMotionProjection::Channel::Look);
}
}  // namespace

void CameraMotionProjection::Extrapolate(unsigned position, unsigned direction) {
    void* const state = owner_.target;
    for (float& component : extrapolated_) component = 0.0f;
    math::MultiplyAdd3IntoFirst(extrapolated_, VectorAt(state, position),
                              VectorAt(state, direction), 0.033333335f);
    basis_ = incoming_.basis;
    if (basis_ != nullptr) math::eMulVector3(extrapolated_, basis_, extrapolated_);
}
void CameraMotionProjection::PublishPosition() {
    sink_ = incoming_.sink;
    sink_->PublishCurrentVector(extrapolated_);
}
void CameraMotionProjection::ScaleDirection(unsigned direction) {
    // The first publication can alias the target pointer or its vector data.
    const float* const vector = VectorAt(owner_.target, direction);
    auto* referenceCell = &incoming_.reference;
    const float* sourceRegister = vector;
    unsigned thirdWord, scaleWord;
    // X/Y differences stay wide until multiplication. Z alone is rounded
    // after subtraction, before the common scale is captured. W stays zero.
    asm volatile("flds (%%eax)\n\t"
                 "movl 8(%%eax),%%eax\n\t"
                 "movl %%eax,%[third]\n\t"
                 "flds 4(%[vector])\n\t"
                 "movl (%%ecx),%%ecx\n\t"
                 "testl %%ecx,%%ecx\n\tjz 1f\n\t"
                 "fxch %%st(1)\n\tfsubs (%%ecx)\n\t"
                 "fxch %%st(1)\n\tfsubs 4(%%ecx)\n\t"
                 "flds %[third]\n\tfsubs 8(%%ecx)\n\tfstps %[third]\n\t"
                 "1: fxch %%st(1)\n\t"
                 "movl (%%edx),%%eax\n\tmovl %%eax,%[scale]\n\t"
                 "fmuls %[scale]\n\tmovl $0,12(%%edi)\n\t"
                 "fstps (%%edi)\n\tfmuls %[scale]\n\tfstps 4(%%edi)\n\t"
                 "flds %[third]\n\tfmuls %[scale]\n\tfstps 8(%%edi)"
                 : [third] "=m"(thirdWord), [scale] "=m"(scaleWord),
                   "+a"(sourceRegister), "+c"(referenceCell)
                 : [vector] "S"(vector), "d"(&sink_->axis[0].valueWord), "D"(slope_)
                 : "cc", "memory", "st", "st(1)", "st(2)");
    if (basis_ != nullptr) math::eMulVector(slope_, basis_, slope_);
}
void CameraMotionProjection::PublishSlope() {
    sink_->PublishSlopeVector(slope_);
}
void CameraMotionProjection::Publish(Channel channel) {
    const unsigned position = channel == Channel::Eye ? 0x40u : 0x60u;
    const unsigned direction = channel == Channel::Eye ? 0x200u : 0x220u;
    Extrapolate(position, direction);
    PublishPosition();
    ScaleDirection(direction);
    PublishSlope();
}

#define PROJECTION_FRONT(helper) \
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t" \
                 "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t" \
                 "andl $-16,%%esp\n\tsubl $8,%%esp\n\t" \
                 "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t" \
                 "call %c[body]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t" \
                 ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $12" \
                 : : [body] "i"(&helper) : "memory")
void NFS_THISCALL ProjectCameraEyeMotion(CameraMover*, CameraMotionCurves3*,
                                        const void*, const float*) {
    PROJECTION_FRONT(ProjectEyeIncoming);
}
void NFS_THISCALL ProjectCameraLookMotion(CameraMover*, CameraMotionCurves3*,
                                         const void*, const float*) {
    PROJECTION_FRONT(ProjectLookIncoming);
}
#undef PROJECTION_FRONT
}  // namespace nfs::camera
NFS_BIND_CODE(0x0046DA10, nfs::camera::ProjectCameraEyeMotion);
NFS_DIAGNOSTIC_CODE(0x0046DA10, nfs::camera::ProjectCameraEyeMotion);
NFS_BIND_CODE(0x0046DB30, nfs::camera::ProjectCameraLookMotion);
NFS_DIAGNOSTIC_CODE(0x0046DB30, nfs::camera::ProjectCameraLookMotion);

#endif
