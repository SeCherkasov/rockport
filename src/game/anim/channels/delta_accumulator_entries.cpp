#include "game/anim/channels/delta_accumulators.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
QuantisedRangeAccumulateBody(volatile unsigned* frame, unsigned descriptor,
                             int applied, int wanted, int width, unsigned table) {
    return nfs::anim::QuantisedRangeAccumulator::Run(
        frame, descriptor, applied, wanted, width, table);
}
extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
MorphTargetAccumulateBody(volatile unsigned* frame, unsigned descriptor,
                          int applied, int wanted, int span) {
    return nfs::anim::MorphTargetAccumulator::Run(
        frame, descriptor, applied, wanted, span);
}

namespace nfs::anim {
// Exact native reserve and conditional save homes precede the private packet.
// The helper may realign its own frame, never the actual argument/save cells.
__attribute__((naked)) unsigned NFS_THISCALL
QuantisedRangeAccumulator::Accumulate(
    const void*, unsigned, int, int, int, const void*, void*) {
    asm volatile(
        "sub $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset 8\n\t"
        "mov 20(%%esp),%%edx\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-16\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-20\n\t"
        "mov 32(%%esp),%%edi\n\t"
        "cmp %%edx,%%edi\n\t"
        "mov %%ecx,%%ebp\n\t"
        "mov %%ebp,12(%%esp)\n\t"
        ".cfi_remember_state\n\t"
        "je 2f\n\t"
        "mov 20(%%esp),%%eax\n\t"
        "lea (%%eax,%%eax,2),%%eax\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-24\n\t"
        "mov 28(%%esp),%%ebx\n\t"
        "lea 4(%%ebp,%%eax,4),%%ecx\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-28\n\t"
        "mov %%ecx,16(%%esp)\n\t"
        "mov %%esp,%%esi\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $24,%%esp\n\t"
        ".cfi_adjust_cfa_offset -24\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        ".cfi_restore_state\n\t"
        "2:\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $24\n\t"
        : : [body] "i"(&QuantisedRangeAccumulateBody) : "memory");
}

__attribute__((naked)) unsigned NFS_THISCALL
MorphTargetAccumulator::Accumulate(
    const void*, int, int, int, const void*, void*, int, const void*) {
    asm volatile(
        "sub $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset 12\n\t"
        "mov 24(%%esp),%%edx\n\t"
        "mov 20(%%esp),%%eax\n\t"
        "cmp %%eax,%%edx\n\t"
        "mov %%ecx,4(%%esp)\n\t"
        "jne 1f\n\t"
        ".cfi_remember_state\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret $28\n\t"
        ".cfi_restore_state\n\t"
        "1:\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-20\n\t"
        "mov 20(%%esp),%%ebx\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-24\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-28\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-32\n\t"
        "mov %%esp,%%ebp\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t"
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
        "ret $28\n\t"
        : : [body] "i"(&MorphTargetAccumulateBody) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0048ff00, nfs::anim::QuantisedRangeAccumulator::Accumulate);
NFS_DIAGNOSTIC_CODE(0x0048ff00, nfs::anim::QuantisedRangeAccumulator::Accumulate);
NFS_BIND_CODE(0x004909f0, nfs::anim::MorphTargetAccumulator::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004909f0, nfs::anim::MorphTargetAccumulator::Accumulate);
