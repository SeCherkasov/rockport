#include "game/lua/tables/packed_table_writer.h"
#include "core/hook.h"

namespace nfs::lua {

int __attribute__((naked, noipa)) PackedTableWriter::Write(ValueStack*, unsigned char*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&WriteIncoming) : "memory");
}
int __attribute__((naked, noipa)) Save_617a80(void*, unsigned char*, unsigned) {
    asm volatile("jmp %P0" :: "i"(&PackedTableWriter::Write) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00617a80, nfs::lua::Save_617a80);
NFS_DIAGNOSTIC_CODE(0x00617a80, nfs::lua::Save_617a80);
