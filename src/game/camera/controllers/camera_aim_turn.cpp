#include "game/camera/controllers/camera_aim_frame.h"

#include "core/hook.h"

namespace nfs::math {
void NormaliseThree(float*, const float*);
void AxisAngleToAffine_6bd980(void*, const void*, unsigned);
void* eMulVector3(void*, const void*, const void*);
}

namespace nfs::camera {
namespace {
using Word = unsigned __attribute__((may_alias));
struct alignas(16) TurnFrame {
    float axis[3];
    unsigned unknown0C;
    float forward[3];
    unsigned unknown1C;
    float matrix[16];
};
static_assert(offsetof(TurnFrame, forward) == 0x10);
static_assert(offsetof(TurnFrame, matrix) == 0x20);
static_assert(sizeof(TurnFrame) == 0x60);

void Difference(float& output, const float& target, const float& origin) {
    // Each native subtraction reaches its F32 publication before the next
    // component is read. The x87 load also retains its NaN/exception behavior.
    asm volatile("flds %[target]\n\tfsubs %[origin]\n\tfstps %[output]"
                 : [output] "=m"(output)
                 : [target] "m"(target), [origin] "m"(origin)
                 : "memory", "st");
}
}  // namespace

void* CameraAimFrame::TurnForwardIncoming(const volatile unsigned* arguments) {
    const float* const target = reinterpret_cast<const float*>(arguments[2]);
    const float* const origin = reinterpret_cast<const float*>(arguments[1]);
    TurnFrame frame;
    for (unsigned axis = 0; axis != 3u; ++axis)
        Difference(frame.axis[axis], target[axis], origin[axis]);
    math::NormaliseThree(frame.axis, frame.axis);
    const unsigned angle = arguments[3];
    math::AxisAngleToAffine_6bd980(frame.matrix, frame.axis, angle);
    void* const output = reinterpret_cast<void*>(arguments[0]);
    // Native4689B7..CE uses three integer stores, with no extra x87 work.
    *reinterpret_cast<volatile Word*>(frame.forward) = 0u;
    *reinterpret_cast<volatile Word*>(frame.forward + 1) = 0u;
    *reinterpret_cast<volatile Word*>(frame.forward + 2) = 0x3f800000u;
    // This accepted transform publishes sixteen bytes and supplies full EAX.
    return math::eMulVector3(output, frame.matrix, frame.forward);
}

void* CameraAimFrame::TurnForward(float* output, const float* origin,
                                 const float* target, unsigned angle) {
    volatile unsigned arguments[4]{reinterpret_cast<unsigned>(output),
        reinterpret_cast<unsigned>(origin), reinterpret_cast<unsigned>(target), angle};
    return TurnForwardIncoming(arguments);
}
void* CameraAimFrame::TurnForwardEntry(float*, const float*, const float*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [body] "i"(&TurnForwardIncoming) : "memory");
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00468960, nfs::camera::CameraAimFrame::TurnForwardEntry);
NFS_DIAGNOSTIC_CODE(0x00468960, nfs::camera::CameraAimFrame::TurnForwardEntry);
