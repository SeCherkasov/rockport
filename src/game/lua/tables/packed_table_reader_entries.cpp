#include "game/lua/tables/packed_table_reader.h"
#include "core/hook.h"

namespace nfs::lua {
int PackedTableReader::Read(ValueStack*, const unsigned char*, unsigned) {
    asm volatile("sub $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\tlea (%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "mov (%%esp),%%ecx\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReadIncoming) : "memory");
}
int __attribute__((naked, noipa)) LoadTable_617f80(void*, const unsigned char*, int) {
    asm volatile("jmp %P0" : : "i"(&PackedTableReader::Read) : "memory");
}
unsigned __attribute__((naked, noipa)) IsNotNumber_5c81c0(float) {
    asm volatile("jmp %P0" : : "i"(&PackedTableReader::ClassifyNumberBits) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x00617f80, nfs::lua::LoadTable_617f80);
NFS_DIAGNOSTIC_CODE(0x00617f80, nfs::lua::LoadTable_617f80);
NFS_BIND_CODE(0x005c81c0, nfs::lua::IsNotNumber_5c81c0);
NFS_DIAGNOSTIC_CODE(0x005c81c0, nfs::lua::IsNotNumber_5c81c0);
