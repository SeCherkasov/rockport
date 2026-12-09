#include "game/containers/pair_sequence.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::containers {
__attribute__((naked, noipa))
unsigned* NFS_THISCALL PairSequence::InsertOneBoundary(
    PairSequenceState*, unsigned*, void*, const void*) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[insert]\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $12"
        : : [insert] "i"(&PairSequence::InsertOneIncoming)
        : "eax", "ecx", "edx", "memory");
}

__attribute__((naked, noipa))
unsigned* NFS_THISCALL PairSequence::InsertOnePooledBoundary(
    PairSequenceState*, unsigned*, void*, const void*) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[insert]\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $12"
        : : [insert] "i"(&PairSequence::InsertOnePooledIncoming)
        : "eax", "ecx", "edx", "memory");
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x004390e0, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x004390e0, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x00439690, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x00439690, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x0043c290, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x0043c290, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x004ce730, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x004ce730, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x004cee30, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x004cee30, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x0050bb80, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x0050bb80, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x0050bda0, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x0050bda0, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x005d7470, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x005d7470, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x005d7510, nfs::containers::PairSequence::InsertOneBoundary);
NFS_DIAGNOSTIC_CODE(0x005d7510, nfs::containers::PairSequence::InsertOneBoundary);
NFS_BIND_CODE(0x005d75c0, nfs::containers::PairSequence::InsertOneBoundary);
NFS_DIAGNOSTIC_CODE(0x005d75c0, nfs::containers::PairSequence::InsertOneBoundary);
NFS_BIND_CODE(0x005d7750, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x005d7750, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x00682f30, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x00682f30, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_BIND_CODE(0x00683690, nfs::containers::PairSequence::InsertOnePooledBoundary);
NFS_DIAGNOSTIC_CODE(0x00683690, nfs::containers::PairSequence::InsertOnePooledBoundary);
