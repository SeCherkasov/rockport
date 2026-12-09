#include "game/anim/sequences/keyed_pose_clip_sampler.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
KeyedPoseClipSampleBody(nfs::anim::KeyedPoseClipSampler* self, unsigned descriptor,
                       int wanted, volatile unsigned* arguments) {
    return nfs::anim::KeyedPoseClipSampler::Run(self, descriptor, wanted, arguments);
}
namespace nfs::anim {
__attribute__((naked)) unsigned NFS_THISCALL KeyedPoseClipSampler::Sample(
    KeyedPoseClipSampler*, float, const void*, float*) {
    asm volatile(
        // Only the public ST0 input and held self/descriptor cross conversion.
        // No native private reserve or unused saved-register homes are copied.
        "flds 4(%%esp)\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%ecx,%%ebp\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "mov 12(%%ebp),%%esi\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        // After two saves, ESP+12 is original S4, followed by S8 and S12.
        "lea 12(%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "ret $12\n\t" : : [body] "i"(&KeyedPoseClipSampleBody) : "memory");
}
} // namespace nfs::anim
NFS_BIND_CODE(0x00498f30, nfs::anim::KeyedPoseClipSampler::Sample);
NFS_DIAGNOSTIC_CODE(0x00498f30, nfs::anim::KeyedPoseClipSampler::Sample);
