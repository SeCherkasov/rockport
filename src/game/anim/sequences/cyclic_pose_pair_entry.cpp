#include "game/anim/sequences/cyclic_pose_pair.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
CyclicPosePairSampleBody(nfs::anim::CyclicPosePair* self, volatile unsigned* arguments) {
    return nfs::anim::CyclicPosePair::Run(self, arguments);
}
namespace nfs::anim {
__attribute__((naked, noipa)) unsigned char NFS_THISCALL NoCyclicCurveSample(CyclicPosePair*, float, unsigned) {
    asm volatile("xorb %%al, %%al\n\tret $8" ::: "eax", "cc");
}

__attribute__((naked)) unsigned NFS_THISCALL CyclicPosePair::Sample(
    CyclicPosePair*, unsigned, void*, unsigned) {
    // Only public S4/S8 and ECX cross this seam; S12 remains unread.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : [body] "i"(&CyclicPosePairSampleBody) : "memory");
}
} // namespace nfs::anim
NFS_BIND_CODE(0x004aa420, nfs::anim::CyclicPosePair::Sample);
NFS_DIAGNOSTIC_CODE(0x004aa420, nfs::anim::CyclicPosePair::Sample);

NFS_BIND_CODE(0x0049c380, nfs::anim::NoCyclicCurveSample);
NFS_DIAGNOSTIC_CODE(0x0049c380, nfs::anim::NoCyclicCurveSample);
