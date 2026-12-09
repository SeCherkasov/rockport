#include "game/anim/channels/packed_rotation_track.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
PackedRotationSampleBody(volatile unsigned* frame, unsigned channel,
                          unsigned heldMask) {
    return nfs::anim::PackedRotationTrack::Run(frame, channel, heldMask);
}

namespace nfs::anim {
__attribute__((naked)) unsigned NFS_THISCALL PackedRotationTrack::Sample(
    void*, float, void*, const unsigned*, unsigned, int, float) {
    asm volatile(
        "mov 20(%%ecx),%%eax\n\t"
        "sub $40,%%esp\n\t"
        ".cfi_adjust_cfa_offset 40\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-48\n\t"
        "mov 56(%%esp),%%ebx\n\t"
        "cmp %%eax,%%ebx\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-52\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-56\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-60\n\t"
        "je 1f\n\t"
        "mov %%ebx,20(%%ecx)\n\t"
        "1:\n\t"
        "mov %%esp,%%edi\n\t"
        // The private helper packet is below the actual F=S-38 frame.
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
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
        "add $40,%%esp\n\t"
        ".cfi_adjust_cfa_offset -40\n\t"
        "ret $24\n\t"
        : : [body] "i"(&PackedRotationSampleBody) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0049be30, nfs::anim::PackedRotationTrack::Sample);
NFS_DIAGNOSTIC_CODE(0x0049be30, nfs::anim::PackedRotationTrack::Sample);
