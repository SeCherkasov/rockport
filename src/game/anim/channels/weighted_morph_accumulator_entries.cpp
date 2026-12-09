#include "game/anim/channels/weighted_morph_accumulator.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
WeightedMorphAccumulateBody(volatile unsigned* frame, unsigned descriptor,
                            int applied, int wanted, int span) {
    return nfs::anim::WeightedMorphAccumulator::Run(
        frame, descriptor, applied, wanted, span);
}

namespace nfs::anim {
__attribute__((naked)) unsigned NFS_THISCALL
WeightedMorphAccumulator::Accumulate(
    void*, int, int, const void*, void*, int, const unsigned short*, float,
    int, const unsigned short*) {
    asm volatile(
        "sub $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset 12\n\t"
        "mov 16(%%esp),%%edx\n\t"
        "mov 20(%%esp),%%eax\n\t"
        "cmp %%edx,%%eax\n\t"
        "mov %%ecx,(%%esp)\n\t"
        "jne 1f\n\t"
        // The equal-frame reply is the wanted word already in EAX.
        ".cfi_remember_state\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret $36\n\t"
        ".cfi_restore_state\n\t"
        "1:\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-20\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-24\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-28\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-32\n\t"
        "mov 48(%%esp),%%edi\n\t"
        "mov %%esp,%%ebx\n\t"
        // Private packet below native F=S-1C; held span is captured before
        // its original argument cell becomes countdown/sample scratch.
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $20,%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret $36\n\t"
        : : [body] "i"(&WeightedMorphAccumulateBody) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00490e70, nfs::anim::WeightedMorphAccumulator::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00490e70, nfs::anim::WeightedMorphAccumulator::Accumulate);
