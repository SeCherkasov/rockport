#include "game/file/streams/stream.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) int StreamService::Close(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamService::CloseIncoming) : "memory");
}

__attribute__((naked, noipa)) int StreamService::CloseLocked(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamService::CloseLockedIncoming) : "memory");
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007c94f0, nfs::file::StreamService::Close);
NFS_DIAGNOSTIC_CODE(0x007c94f0, nfs::file::StreamService::Close);
NFS_BIND_CODE(0x007c95b0, nfs::file::StreamService::CloseLocked);
NFS_DIAGNOSTIC_CODE(0x007c95b0, nfs::file::StreamService::CloseLocked);
