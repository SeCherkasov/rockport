#include "game/lua/tables/table_resizing.h"
#include "core/hook.h"

namespace nfs::lua {
// ESI is held, but the original state formal is read after Measure.
void __attribute__((naked, noipa)) Rehash_60bcb0(ValueStack*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&TableResizing::Rehash) : "memory");
}
// Retained accepted607B60 transport: original state stays borrowed.
void __attribute__((naked, noipa)) SetArrayVector_607b60(ValueStack*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&TableResizing::ResizeArray) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x0060bcb0, nfs::lua::Rehash_60bcb0);
NFS_DIAGNOSTIC_CODE(0x0060bcb0, nfs::lua::Rehash_60bcb0);
NFS_BIND_CODE(0x00607b60, nfs::lua::SetArrayVector_607b60);
NFS_DIAGNOSTIC_CODE(0x00607b60, nfs::lua::SetArrayVector_607b60);
