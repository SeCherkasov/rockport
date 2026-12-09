#include "game/file/streams/stream.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) unsigned StreamService::Read(void*, unsigned, unsigned, Stream*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamService::ReadIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned StreamService::Write(const void*, unsigned, unsigned, Stream*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamService::WriteIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x007caef0, nfs::file::StreamService::Read);
NFS_DIAGNOSTIC_CODE(0x007caef0, nfs::file::StreamService::Read);
NFS_BIND_CODE(0x007cb730, nfs::file::StreamService::Write);
NFS_DIAGNOSTIC_CODE(0x007cb730, nfs::file::StreamService::Write);
