#include "game/containers/pair_sequence.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::containers {
__attribute__((naked, noipa))
unsigned NFS_THISCALL InsertPairsIncoming(PairSequenceState*, void*, unsigned,
                                         const void*) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[insert]\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $12"
        : : [insert] "i"(&PairSequence::InsertIncoming)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x005d6960, nfs::containers::InsertPairsIncoming);
NFS_DIAGNOSTIC_CODE(0x005d6960, nfs::containers::InsertPairsIncoming);
NFS_BIND_CODE(0x005d6bd0, nfs::containers::InsertPairsIncoming);
NFS_DIAGNOSTIC_CODE(0x005d6bd0, nfs::containers::InsertPairsIncoming);
