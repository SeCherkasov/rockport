#include "game/camera/controllers/camera_ground_settler.h"
#include "game/camera/controllers/camera_aim_frame.h"
#include "game/camera/controllers/camera_clearance_scene.h"
#include "core/hook.h"

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*, const void*);
}
namespace nfs::math {
void* eMulVector3(void*, const void*, const void*);
}

namespace nfs::camera {
CameraGroundSettlement::CameraGroundSettlement(CameraGroundSettler& owner,
                                               CameraGroundArguments& incoming)
    : owner_(owner), incoming_(incoming) {}

void CameraGroundSettlement::CaptureFrame() {
    InvertRigidTransform_6bde60(frame_, incoming_.transform);
    // Native47C716/71D captures these only after the inverse call. Both
    // remain held through the live clearance-list probes and final re-aim.
    __builtin_memcpy(&origin_, frame_ + 14, sizeof origin_);
    planarMotion_ = incoming_.planarMotion;
    point_ = incoming_.point;
}

void CameraGroundSettlement::RaiseEye() {
    for (unsigned steps = 0;;) {
        const long double clearance = ProbeCameraVerticalClearance(
            &owner_, frame_ + 12, reinterpret_cast<unsigned>(point_),
            reinterpret_cast<unsigned>(planarMotion_));
        if (steps >= 16) return;
        const float zero = 0.0f;
        unsigned char above;
        // FCOM's unordered/invalid behavior is deliberate; an ordinary C++
        // comparison may select FUCOM and change the qNaN exception boundary.
        asm volatile("fldt %[room]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
                     "testb $0x41, %%ah\n\tsete %[above]"
            : [above] "=qm"(above)
            : [room] "m"(clearance), [zero] "m"(zero)
            : "eax", "cc", "st");
        if (!above) return;
        // Only the sum is narrowed; the probe's extended reply participates
        // directly. The second probe is observable and its reply discarded.
        frame_[14] = static_cast<float>(frame_[14] + clearance);
        moved_ = true;
        ++steps;
        ProbeCameraVerticalClearance(
            &owner_, frame_ + 12, reinterpret_cast<unsigned>(point_),
            reinterpret_cast<unsigned>(planarMotion_));
    }
}

void CameraGroundSettlement::FilterDrop() {
    matrix_ = incoming_.transform;
    const float* const matrix = matrix_;
    const float one = 1.0f, nearAxis = 0.9f, half = 0.5f;
    float midpoint;
    // One wide interval: drop and dot remain in x87 through the conditional
    // clamp. FST previousDrop does not narrow the retained drop. Midpoint is
    // F32 before the filtered history and inverse-frame Z are updated.
    asm volatile(
        "flds 56(%[frame])\n\tfsubs %[origin]\n\t"
        "movl 0(%[matrix]), %%eax\n\t"
        "flds 120(%[owner])\n\tfmuls 8(%[matrix])\n\t"
        "flds 116(%[owner])\n\tfmuls 4(%[matrix])\n\tfaddp\n\t"
        "flds 0(%[matrix])\n\tfmuls 112(%[owner])\n\tfaddp\n\t"
        "flds 4(%[matrix])\n\tflds 8(%[matrix])\n\t"
        "movl %%eax, 112(%[owner])\n\tfxch %%st(1)\n\t"
        "fstps 116(%[owner])\n\tfstps 120(%[owner])\n\t"
        "flds 0(%[motion])\n\tflds 4(%[motion])\n\t"
        "fld %%st(1)\n\tfmulp %%st, %%st(2)\n\t"
        "fld %%st(0)\n\tfmul %%st(1), %%st\n\tfaddp %%st, %%st(2)\n\t"
        "fxch %%st(1)\n\tfsqrt\n\tfstp %%st(1)\n\t"
        "fcomps %[one]\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 1f\n\t"
        "fcomps %[near]\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tjne 2f\n\t"
        "fcoms 108(%[owner])\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 2f\n\t"
        "fstp %%st(0)\n\tflds 108(%[owner])\n\tjmp 2f\n\t"
        "1: fstp %%st(0)\n\t"
        "2: fsts 108(%[owner])\n\tfld %%st(0)\n\t"
        "fadds 104(%[owner])\n\tfmuls %[half]\n\tfstps %[middle]\n\t"
        "fsubs %[middle]\n\tfadds 104(%[owner])\n\tfstps 104(%[owner])\n\t"
        "flds %[middle]\n\tfadds %[origin]\n\tfstps 56(%[frame])"
        : [middle] "=m"(midpoint)
        : [owner] "r"(&owner_), [matrix] "r"(matrix),
          [motion] "r"(planarMotion_), [frame] "r"(frame_),
          [origin] "m"(origin_), [one] "m"(one), [near] "m"(nearAxis),
          [half] "m"(half)
        : "eax", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
}

bool CameraGroundSettlement::ProjectAndReaim() {
    float shifted[4];
    // Native holds the post-probe matrix through history publication, even
    // if that publication aliases the incoming transform cell.
    math::eMulVector3(shifted, matrix_, point_);
    const float zero = 0.0f;
    unsigned char inFront;
    asm volatile("flds %[z]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\tsetp %[answer]"
        : [answer] "=qm"(inFront) : [z] "m"(shifted[2]), [zero] "m"(zero)
        : "eax", "cc", "st");
    if (!inFront) return false;

    float* const transform = incoming_.transform;
    const float one = 1.0f;
    float placed[2];
    asm volatile("flds %[one]\n\tfdivs %[z]\n\tflds %[x]\n\t"
                 "fmul %%st(1), %%st\n\tfstps %[outX]\n\t"
                 "fmuls %[y]\n\tfstps %[outY]"
        : [outX] "=m"(placed[0]), [outY] "=m"(placed[1])
        : [one] "m"(one), [x] "m"(shifted[0]), [y] "m"(shifted[1]),
          [z] "m"(shifted[2]) : "memory", "st", "st(1)");
    ReaimCameraTransform(&owner_, transform, frame_ + 12, point_, placed);
    return moved_;
}

bool CameraGroundSettlement::Settle() {
    CaptureFrame();
    RaiseEye();
    FilterDrop();
    return ProjectAndReaim();
}

__attribute__((noipa)) static bool SettleIncoming(CameraGroundSettler* owner,
                                                 CameraGroundArguments* args) {
    CameraGroundSettlement operation(*owner, *args);
    return operation.Settle();
}

// Actual original three-word packet; a private copied parameter array would
// lose the late transform reads if a clearance callback aliases that cell.
__attribute__((naked,noinline)) bool NFS_THISCALL SettleCameraAgainstGround(
    CameraGroundSettler*, float*, const float*, const float*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t"
                 ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %c[run]\n\taddl $8,%%esp\n\tleave\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $12"
                 : : [run] "i"(&SettleIncoming) : "memory");
}
} // namespace nfs::camera
NFS_BIND_CODE(0x0047c6f0, nfs::camera::SettleCameraAgainstGround);
NFS_DIAGNOSTIC_CODE(0x0047c6f0, nfs::camera::SettleCameraAgainstGround);
