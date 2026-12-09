#include "game/stl/algorithms/byte_record_sort.h"
#include "core/hook.h"

namespace nfs::stl {
// 7C5250: preserve the four physical argument cells for callback-visible
// reloads. The algorithm and pending range ownership remain ordinary C++.
__attribute__((naked, noipa)) void ByteRecordSort::NativeEntry(void*, unsigned, unsigned, const void*) {
    asm volatile("cmpl $2,8(%%esp)\n\tjb 1f\n\tcmpl $0,12(%%esp)\n\tje 1f\n\t"
                 "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t1: ret"
                 : : "i"(&RunBorrowed));
}
}
NFS_BIND_CODE(0x007c5250, nfs::stl::ByteRecordSort::NativeEntry);
NFS_DIAGNOSTIC_CODE(0x007c5250, nfs::stl::ByteRecordSort::NativeEntry);
