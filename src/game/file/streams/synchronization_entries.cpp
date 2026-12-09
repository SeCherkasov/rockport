#include "game/file/streams/synchronization.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) int StreamSynchronization::Flush(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamSynchronization::FlushIncoming) : "memory");
}

__attribute__((naked, noipa)) int StreamSynchronization::FlushAndCommit(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamSynchronization::CommitIncoming) : "memory");
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007d7190, nfs::file::StreamSynchronization::Flush);
NFS_DIAGNOSTIC_CODE(0x007d7190, nfs::file::StreamSynchronization::Flush);
NFS_BIND_CODE(0x007d7220, nfs::file::StreamSynchronization::FlushAndCommit);
NFS_DIAGNOSTIC_CODE(0x007d7220, nfs::file::StreamSynchronization::FlushAndCommit);
NFS_BIND_CODE(0x007d7260, nfs::file::StreamSynchronization::DrainBuffer);
NFS_DIAGNOSTIC_CODE(0x007d7260, nfs::file::StreamSynchronization::DrainBuffer);
