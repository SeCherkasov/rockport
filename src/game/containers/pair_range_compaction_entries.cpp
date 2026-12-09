#include "game/containers/pair_range.h"
#include "game/containers/pair_sequence.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::containers {
__attribute__((naked, noipa))
void* NFS_THISCALL ErasePairIncoming(PairSequenceState*, void*, void*) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[erase]\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $8"
        : : [erase] "i"(&PairSequence::EraseIncoming)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x00676680, nfs::containers::PairRange::CopyExceptKey);
NFS_DIAGNOSTIC_CODE(0x00676680, nfs::containers::PairRange::CopyExceptKey);
NFS_BIND_CODE(0x006f05a0, nfs::containers::PairRange::CopyExceptKey);
NFS_DIAGNOSTIC_CODE(0x006f05a0, nfs::containers::PairRange::CopyExceptKey);
NFS_BIND_CODE(0x006f0600, nfs::containers::PairRange::CopyExceptKey);
NFS_DIAGNOSTIC_CODE(0x006f0600, nfs::containers::PairRange::CopyExceptKey);
NFS_BIND_CODE(0x006f0660, nfs::containers::PairRange::CopyExceptKey);
NFS_DIAGNOSTIC_CODE(0x006f0660, nfs::containers::PairRange::CopyExceptKey);
NFS_BIND_CODE(0x004cb560, nfs::containers::ErasePairIncoming);
NFS_DIAGNOSTIC_CODE(0x004cb560, nfs::containers::ErasePairIncoming);
NFS_BIND_CODE(0x00509300, nfs::containers::ErasePairIncoming);
NFS_DIAGNOSTIC_CODE(0x00509300, nfs::containers::ErasePairIncoming);
NFS_BIND_CODE(0x005d5240, nfs::containers::ErasePairIncoming);
NFS_DIAGNOSTIC_CODE(0x005d5240, nfs::containers::ErasePairIncoming);
