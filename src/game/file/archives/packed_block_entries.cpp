#include "game/file/archives/packed_block.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) unsigned PackedBlock::WriteRaw(const void*, unsigned, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&PackedBlock::WriteRawIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x006501a0, nfs::file::PackedBlock::WriteRaw);
NFS_DIAGNOSTIC_CODE(0x006501a0, nfs::file::PackedBlock::WriteRaw);
NFS_BIND_CODE(0x00650310, nfs::file::PackedBlock::IsRecognized);
NFS_DIAGNOSTIC_CODE(0x00650310, nfs::file::PackedBlock::IsRecognized);
