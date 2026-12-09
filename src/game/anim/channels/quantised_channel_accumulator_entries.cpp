#include "game/anim/channels/quantised_channel_accumulator.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
QuantisedChannelAccumulateBody(volatile unsigned* frame, unsigned table,
                               int from, int upto, unsigned channels) {
    return nfs::anim::QuantisedChannelAccumulator::Run(
        frame, table, from, upto, channels);
}

namespace nfs::anim {
// S is the original incoming ESP. The equal-frame arm retains incoming EAX
// physically in the register, before any instruction that writes it. The
// unequal arm replaces it at the same native first-term and IDIV operations.
__attribute__((naked)) unsigned NFS_THISCALL
QuantisedChannelAccumulator::Accumulate(
    void*, unsigned, int, int, int, const void*, void*, int,
    const unsigned short*, float) {
    asm volatile(
        "sub $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset 12\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-20\n\t"
        "mov 28(%%esp),%%ebp\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-24\n\t"
        "mov 36(%%esp),%%esi\n\t"
        "cmp %%ebp,%%esi\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-28\n\t"
        "mov %%ecx,%%edi\n\t"
        "mov %%edi,20(%%esp)\n\t"
        "jne 1f\n\t"
        ".cfi_remember_state\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret $36\n\t"
        ".cfi_restore_state\n\t"
        "1:\n\t"
        "mov 28(%%esp),%%eax\n\t"
        "lea (%%eax,%%eax,2),%%eax\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-32\n\t"
        "lea 4(%%edi,%%eax,4),%%ebx\n\t"
        "mov 36(%%esp),%%eax\n\t"
        "cltd\n\t"
        "idivl 56(%%esp)\n\t"
        "mov %%ebx,20(%%esp)\n\t"
        "mov %%eax,%%ecx\n\t"
        "mov %%ecx,16(%%esp)\n\t"
        // A separate packet below S-1C passes held registers plus the
        // address of the actual cells, rather than copies of those cells.
        "mov %%esp,%%edx\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $20,%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret $36\n\t"
        : : [body] "i"(&QuantisedChannelAccumulateBody) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00490370, nfs::anim::QuantisedChannelAccumulator::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00490370, nfs::anim::QuantisedChannelAccumulator::Accumulate);
