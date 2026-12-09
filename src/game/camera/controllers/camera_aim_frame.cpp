#include "game/camera/controllers/camera_aim_frame.h"
#include "game/math/matrices/matrix.h"
#include "core/hook.h"

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);
}
namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);
}
namespace nfs::camera {

CameraAimFrame::CameraAimFrame(float* matrix, const float* eye, const float* target)
    : matrix_(matrix), eye_(eye), target_(target) {}

void CameraAimFrame::CaptureUp() {
    // FLD/FCHS/FSTP preserves the original F32/NaN boundary. A raw sign-bit
    // toggle would skip the x87 load. The unused fourth word is not seeded.
    for (unsigned axis = 0; axis != 3; ++axis) {
        asm volatile("flds %[source]\n\tfchs\n\tfstps %[output]"
                     : [output] "=m"(up_[axis])
                     : [source] "m"(matrix_[1 + axis * 4])
                     : "st", "memory");
    }
}
void CameraAimFrame::BuildFrames() {
    ::nfs::math::BuildLookAtMatrix(frame_, eye_, target_, up_);
    InvertRigidTransform_6bde60(inverse_, frame_);
}
void CameraAimFrame::ProjectTarget() {
    // The accepted vector operation publishes all sixteen bytes.
    ::nfs::math::eMulVector3(localTarget_, frame_, target_);
}
void CameraAimFrame::ApplyPlanarOffset(const float* offset) {
    localTarget_[0] = static_cast<float>(static_cast<long double>(localTarget_[0]) -
        static_cast<long double>(localTarget_[2]) * offset[0]);
    asm volatile("" : : : "memory");
    localTarget_[1] = static_cast<float>(static_cast<long double>(localTarget_[1]) -
        static_cast<long double>(localTarget_[2]) * offset[1]);
    asm volatile("" : : : "memory");
}
void CameraAimFrame::PublishAim() {
    ::nfs::math::eMulVector3(movedTarget_, inverse_, localTarget_);
    ::nfs::math::BuildLookAtMatrix(matrix_, eye_, movedTarget_, up_);
}
void CameraAimFrame::Reaim(const float* volatile& offset) {
    CaptureUp();
    BuildFrames();
    ProjectTarget();
    // Native468B5A reads this original pointer after the three math calls,
    // then holds it through the ordered X and Y F32 publications.
    const float* const heldOffset = offset;
    ApplyPlanarOffset(heldOffset);
    PublishAim();
}

namespace {
struct __attribute__((may_alias)) AimIncoming {
    float* volatile matrix;
    const float* volatile eye;
    const float* volatile target;
    const float* volatile offset;
};
static_assert(sizeof(AimIncoming) == 16);
__attribute__((noinline, noipa)) void ReaimIncoming(AimIncoming* incoming) {
    float* const matrix = incoming->matrix;
    const float* const eye = incoming->eye;
    const float* const target = incoming->target;
    CameraAimFrame frame(matrix, eye, target);
    frame.Reaim(incoming->offset);
}
} // namespace

__attribute__((naked, noinline, noipa))
void NFS_THISCALL ReaimCameraTransform(void*, float*, const float*,
                                      const float*, const float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %c[body]\n\taddl $4,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $16"
        : : [body] "i"(&ReaimIncoming) : "memory");
    __builtin_unreachable();
}
} // namespace nfs::camera
NFS_BIND_CODE(0x00468af0, nfs::camera::ReaimCameraTransform);
NFS_DIAGNOSTIC_CODE(0x00468af0, nfs::camera::ReaimCameraTransform);
