#include "core/original_data/shared/camera_support_tables.h"
#include "game/attrib/legacy/cameraanchor.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/spanvector.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {

void CameraAnchor::CaptureRangeFrame(void* frame, float& travelled) {
    // Distance is rounded before Copy; frame/self may overlap.
    asm volatile("fstps %[travelled]"
        : [travelled] "=m"(travelled)
        : "t"(::nfs::Named<decltype(::nfs::math::Distance3)>(
                  &::nfs::math::Distance3)(range.previousPosition,
                  reinterpret_cast<const float*>(static_cast<unsigned char*>(frame) + 0x30)))
        : "memory", "st");
    ::nfs::Named<decltype(::nfs::math::CopyMatrix4x4_444fe0)>(
        &::nfs::math::CopyMatrix4x4_444fe0)(range.rotation, frame);
}

// Native 468FA0: ECX + four words, RET16. Keep the ordered numeric kernel
// here, rather than moving elapsed/point into copied helper arguments.
void NFS_THISCALL CameraAnchor::UpdateRange(CameraAnchor* self, float elapsed,
                                           void* frame, const float* point, unsigned) {
    struct alignas(16) NumericFrame {
        float travelled;
        unsigned previous;
        float length;
        unsigned reserved;
        float rate[3];
        unsigned accepted;
#ifndef _WIN32
        const float* elapsedAddress;
        const float* const* pointAddress;
#endif
    } work;
    static_assert(__builtin_offsetof(NumericFrame, rate) == 16);
    self->CaptureRangeFrame(frame, work.travelled);

#ifndef _WIN32
    work.elapsedAddress = &elapsed;
    work.pointAddress = &point;
#endif
    unsigned replyEax;
    unsigned replyEcx;
    unsigned replyEdx;
    // Raw publications precede the original four-slot square-root stream.
    // Retain wide Y/Z until the two final pops; elapsed stays a formal word.
    asm volatile(
        "xorl %%ecx, %%ecx\n\t"
        "movl %%ecx, 0x88(%[self])\n\t"
        "movl %%ecx, 0x84(%[self])\n\t"
        "movl %%ecx, 0x80(%[self])\n\t"
        "movl 0x30(%[frame]), %%eax\n\t"
        "movl %%eax, 0x20(%[self])\n\t"
        "movl 0x34(%[frame]), %%edx\n\t"
        "movl %%edx, 0x24(%[self])\n\t"
        "movl 0x38(%[frame]), %%eax\n\t"
        "movl %%eax, 0x28(%[self])\n\t"
#ifdef _WIN32
        "movl %[point], %%eax\n\t"
#else
        "movl 36(%[work]), %%eax\n\t"
        "movl (%%eax), %%eax\n\t"
#endif
        "flds 4(%%eax)\n\t"
        "movl (%%eax), %%edx\n\t"
        "flds 8(%%eax)\n\t"
        "movl %%edx, (%[self])\n\t"
        "fld %%st(1)\n\t"
        "movl 0x10(%[self]), %%eax\n\t"
        "fstps 4(%[self])\n\t"
        "movl %%eax, 4(%[work])\n\t"
        "fsts 8(%[self])\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds (%[self])\n\t"
        "fstp %%st(3)\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fsqrt\n\t"
        "fstps 8(%[work])\n\t"
        "movl 8(%[work]), %%edx\n\t"
        "fstp %%st(0)\n\t"
        "movl %%edx, 0x10(%[self])\n\t"
        "fstp %%st(0)\n\t"
#ifdef _WIN32
        "flds %[elapsed]\n\t"
#else
        "pushl %%eax\n\t"
        "movl 32(%[work]), %%eax\n\t"
        "flds (%%eax)\n\t"
        "popl %%eax\n\t"
#endif
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 2f\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
#ifdef _WIN32
        "fdivs %[elapsed]\n\t"
#else
        "pushl %%eax\n\t"
        "movl 32(%[work]), %%eax\n\t"
        "fdivs (%%eax)\n\t"
        "popl %%eax\n\t"
#endif
        "flds (%[work])\n\t"
        "fmul %%st(1), %%st\n\t"
        "fcomps " NFS_ASM_AT(sharedFloat300, +0x0, 0x00894ae4) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp 1f\n\t"
        "flds 8(%[work])\n\t"
        "fsubs 4(%[work])\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 16(%[work])\n\t"
        "movl %%ecx, 20(%[work])\n\t"
        "movl %%ecx, 24(%[work])\n\t"
        "fstp %%st(0)\n\t"
        "movl $1, 28(%[work])\n\t"
        "jmp 3f\n\t"
        "1: fstp %%st(0)\n\t"
        "2: movl %%ecx, 0x48(%[self])\n\t"
        "movl %%ecx, 0x44(%[self])\n\t"
        "movl %%ecx, 0x40(%[self])\n\t"
        "movl $0, 28(%[work])\n\t"
        "3:"
        : "=&a"(replyEax), "=&c"(replyEcx), "=&d"(replyEdx),
          [storage] "+m"(work)
        : [self] "r"(self), [frame] "r"(frame), [work] "r"(&work)
#ifdef _WIN32
          , [point] "m"(point), [elapsed] "m"(elapsed)
#endif
        : "cc", "memory", "st", "st(1)", "st(2)", "st(3)");
    if (work.accepted != 0) {
        // 45ED20 tail-jumps to 6BD940, which forwards the three words to
        // D3DXVec3Transform. Keep its physical replies through RET 16.
        asm volatile(
            "leal 16(%[work]), %%edx\n\t"
            "pushl %%edx\n\t"
            "leal 0x50(%[self]), %%eax\n\t"
            "pushl %%eax\n\t"
            "leal 0x40(%[self]), %%edx\n\t"
            "pushl %%edx\n\t"
            "call " NFS_ASM_CODE(4582688) "\n\t"
            "addl $12, %%esp"
            : "+a"(replyEax), "+c"(replyEcx), "+d"(replyEdx)
            : [self] "r"(self), [work] "r"(&work)
            : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
              "st(4)", "st(5)", "st(6)", "st(7)");
    }
    asm volatile("" : "+a"(replyEax), "+c"(replyEcx), "+d"(replyEdx)
                 : : "memory");
}

} // namespace nfs::attrib

NFS_BIND_CODE(0x00468fa0, nfs::attrib::CameraAnchor::UpdateRange);
NFS_DIAGNOSTIC_CODE(0x00468fa0, nfs::attrib::CameraAnchor::UpdateRange);
