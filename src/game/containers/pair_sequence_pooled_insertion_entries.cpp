#include "game/containers/pair_sequence.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::containers {
__attribute__((naked, noipa))
unsigned NFS_THISCALL PairSequence::InsertPooledBoundary(PairSequenceState*, void*, unsigned,
                                         const void*) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[insert]\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $12"
        : : [insert] "i"(&PairSequence::InsertPooledIncoming)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x00435e30, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_DIAGNOSTIC_CODE(0x00435e30, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_BIND_CODE(0x004364e0, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_DIAGNOSTIC_CODE(0x004364e0, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_BIND_CODE(0x004cd920, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_DIAGNOSTIC_CODE(0x004cd920, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_BIND_CODE(0x0050b4a0, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_DIAGNOSTIC_CODE(0x0050b4a0, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_BIND_CODE(0x005d66e0, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_DIAGNOSTIC_CODE(0x005d66e0, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_BIND_CODE(0x00681e20, nfs::containers::PairSequence::InsertPooledBoundary);
NFS_DIAGNOSTIC_CODE(0x00681e20, nfs::containers::PairSequence::InsertPooledBoundary);
