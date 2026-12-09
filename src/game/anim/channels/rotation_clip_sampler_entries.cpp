#include "game/anim/channels/rotation_clip_sampler.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
RotationClipSampleBody(volatile unsigned* frame, unsigned self,
                        unsigned scalingByte) {
    return nfs::anim::RotationClipSampler::Run(frame, self, scalingByte);
}

namespace nfs::anim {
__attribute__((naked)) unsigned NFS_THISCALL RotationClipSampler::Sample(
    void*, float, void*, void*) {
    asm volatile(
        "sub $52,%%esp\n\t"
        ".cfi_adjust_cfa_offset 52\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-60\n\t"
        "mov %%ecx,%%ebx\n\t"
        "mov 18(%%ebx),%%al\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-64\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-68\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-72\n\t"
        "mov %%ebx,24(%%esp)\n\t"
        "mov %%esp,%%edi\n\t"
        // Only the private helper packet is below F=S-44h. All named
        // argument/scratch cells above F retain their native addresses.
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "mov $1,%%al\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "add $52,%%esp\n\t"
        ".cfi_adjust_cfa_offset -52\n\t"
        "ret $12\n\t"
        : : [body] "i"(&RotationClipSampleBody) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x004a7590, nfs::anim::RotationClipSampler::Sample);
NFS_DIAGNOSTIC_CODE(0x004a7590, nfs::anim::RotationClipSampler::Sample);
