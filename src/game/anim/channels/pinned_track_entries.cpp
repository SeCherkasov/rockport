#include "game/anim/channels/track_samplers.h"
#include "game/anim/channels/weighted_morph_accumulator.h"
#include "core/hook.h"

namespace nfs::anim {
// Only the ABI frame differs between these two whole pinned operations.
// The selector token comparison precedes the actual final EDI home; the
// owner receives that comparison result instead of reading the token again.
#define PINNED_TRACK_ENTRY(owner, locals, ebxHome, ebpHome, esiHome, ediHome) \
    __attribute__((naked)) unsigned NFS_THISCALL \
    owner::SamplePinned(void*, float, void*, void*) { \
        asm volatile( \
            "mov 12(%%esp),%%eax\n\t" \
            "sub $" #locals ",%%esp\n\t" \
            ".cfi_adjust_cfa_offset " #locals "\n\t" \
            "push %%ebx\n\t" \
            ".cfi_adjust_cfa_offset 4\n\t" \
            ".cfi_offset 3," #ebxHome "\n\t" \
            "push %%ebp\n\t" \
            ".cfi_adjust_cfa_offset 4\n\t" \
            ".cfi_offset 5," #ebpHome "\n\t" \
            "push %%esi\n\t" \
            ".cfi_adjust_cfa_offset 4\n\t" \
            ".cfi_offset 6," #esiHome "\n\t" \
            "mov %%ecx,%%esi\n\t" \
            "cmp 32(%%esi),%%eax\n\t" \
            "push %%edi\n\t" \
            ".cfi_adjust_cfa_offset 4\n\t" \
            ".cfi_offset 7," #ediHome "\n\t" \
            "mov %%eax,%%edx\n\t" \
            "setne %%cl\n\t" \
            "movzbl %%cl,%%ecx\n\t" \
            "sub $36,%%esp\n\t" \
            ".cfi_adjust_cfa_offset 36\n\t" \
            "lea 36(%%esp),%%eax\n\t" \
            "push %%ecx\n\t" \
            ".cfi_adjust_cfa_offset 4\n\t" \
            "push %%edx\n\t" \
            ".cfi_adjust_cfa_offset 4\n\t" \
            "push %%esi\n\t" \
            ".cfi_adjust_cfa_offset 4\n\t" \
            "push %%eax\n\t" \
            ".cfi_adjust_cfa_offset 4\n\t" \
            "call %P[body]\n\t" \
            "add $16,%%esp\n\t" \
            ".cfi_adjust_cfa_offset -16\n\t" \
            "add $36,%%esp\n\t" \
            ".cfi_adjust_cfa_offset -36\n\t" \
            "pop %%edi\n\t" \
            ".cfi_adjust_cfa_offset -4\n\t" \
            ".cfi_restore 7\n\t" \
            "pop %%esi\n\t" \
            ".cfi_adjust_cfa_offset -4\n\t" \
            ".cfi_restore 6\n\t" \
            "pop %%ebp\n\t" \
            ".cfi_adjust_cfa_offset -4\n\t" \
            ".cfi_restore 5\n\t" \
            "movb $1,%%al\n\t" \
            "pop %%ebx\n\t" \
            ".cfi_adjust_cfa_offset -4\n\t" \
            ".cfi_restore 3\n\t" \
            "add $" #locals ",%%esp\n\t" \
            ".cfi_adjust_cfa_offset -" #locals "\n\t" \
            "ret $12\n\t" \
            : : [body] "i"(&owner::RunPinned) : "memory"); \
    }
PINNED_TRACK_ENTRY(ScalarTrackSampler, 12, -20, -24, -28, -32)
PINNED_TRACK_ENTRY(FourWordTrackSampler, 28, -36, -40, -44, -48)
#undef PINNED_TRACK_ENTRY

__attribute__((naked)) unsigned
ScalarTrackSampler::InterpolatePinned(const PinnedInterpolationPacket*) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "push 28(%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 24(%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 20(%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 8(%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov 4(%%eax),%%edx\n\t"
        "add $1,%%edx\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 4(%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        // Preserve the physical EAX output seed and EDX wanted index,
        // not a byte/Boolean bridge. ECX is the late captured decoder.
        "mov (%%eax),%%ecx\n\t"
        "mov 12(%%eax),%%eax\n\t"
        "call %P[weighted]\n\t"
        ".cfi_adjust_cfa_offset -36\n\t"
        "ret\n\t"
        : : [weighted] "i"(&WeightedMorphAccumulator::Accumulate) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x004a1aa0, nfs::anim::ScalarTrackSampler::SamplePinned);
NFS_DIAGNOSTIC_CODE(0x004a1aa0, nfs::anim::ScalarTrackSampler::SamplePinned);
NFS_BIND_CODE(0x004a1c60, nfs::anim::FourWordTrackSampler::SamplePinned);
NFS_DIAGNOSTIC_CODE(0x004a1c60, nfs::anim::FourWordTrackSampler::SamplePinned);
