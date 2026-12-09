#include "game/file/streams/stream.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) Stream* StreamService::Open(const char*, const char*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamService::OpenIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x007c9660, nfs::file::StreamService::Open);
NFS_DIAGNOSTIC_CODE(0x007c9660, nfs::file::StreamService::Open);
NFS_BIND_CODE(0x007c9790, nfs::file::StreamService::OpenDefaultSharing);
NFS_DIAGNOSTIC_CODE(0x007c9790, nfs::file::StreamService::OpenDefaultSharing);
