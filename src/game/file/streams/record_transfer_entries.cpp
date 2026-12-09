#include "game/file/streams/record_transfer.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) unsigned StreamRecords::Read(void*, unsigned, unsigned, Stream*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl $0\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&StreamRecords::TransferIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned StreamRecords::Write(const void*, unsigned, unsigned, Stream*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl $1\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&StreamRecords::TransferIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x007caf70, nfs::file::StreamRecords::Read);
NFS_DIAGNOSTIC_CODE(0x007caf70, nfs::file::StreamRecords::Read);
NFS_BIND_CODE(0x007cb7b0, nfs::file::StreamRecords::Write);
NFS_DIAGNOSTIC_CODE(0x007cb7b0, nfs::file::StreamRecords::Write);
