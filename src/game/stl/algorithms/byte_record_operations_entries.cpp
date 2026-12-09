#include "game/stl/algorithms/byte_record_operations.h"
#include "core/hook.h"

namespace nfs::stl {
__attribute__((naked, noipa)) void ByteRecordOperations::SwapEntry(void*, void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&SwapIncoming) : "memory");
}
__attribute__((naked, noipa)) void ByteRecordOperations::SortEntry(void*, void*, unsigned, RecordComparison*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&SortIncoming) : "memory");
}
}
NFS_BIND_CODE(0x007C55F0, nfs::stl::ByteRecordOperations::SortEntry);
NFS_DIAGNOSTIC_CODE(0x007C55F0, nfs::stl::ByteRecordOperations::SortEntry);
NFS_BIND_CODE(0x007C5660, nfs::stl::ByteRecordOperations::SwapEntry);
NFS_DIAGNOSTIC_CODE(0x007C5660, nfs::stl::ByteRecordOperations::SwapEntry);
