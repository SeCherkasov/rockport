#include "game/lua/tables/table_length.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::lua {

int __attribute__((naked, noipa)) TableLength::Get(ValueStack*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&GetIncoming) : "memory");
}
void __attribute__((naked, noipa)) TableLength::Set(ValueStack*, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&SetIncoming) : "memory");
}
int __attribute__((naked, noipa)) TableLength_616000(void*, int) {
    asm volatile("jmp %P0" :: "i"(&TableLength::Get) : "memory");
}
void __attribute__((naked, noipa)) SetTableCount_615eb0(void*, int, int) {
    asm volatile("jmp %P0" :: "i"(&TableLength::Set) : "memory");
}
NFS_TAKES_ESI_CDECL void __attribute__((naked, noipa)) InitWeakRegistrySlot_615cb0() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&TableLength::EnsureWeakRegistry) : "memory");
}
NFS_TAKES_EDI_CDECL int __attribute__((naked, noipa)) ToCount_60c3d0(int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&TableLength::ReadTopAndDrop) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00615cb0, nfs::lua::InitWeakRegistrySlot_615cb0);
NFS_DIAGNOSTIC_CODE(0x00615cb0, nfs::lua::InitWeakRegistrySlot_615cb0);
NFS_BIND_CODE(0x00615eb0, nfs::lua::SetTableCount_615eb0);
NFS_DIAGNOSTIC_CODE(0x00615eb0, nfs::lua::SetTableCount_615eb0);
NFS_BIND_CODE(0x00616000, nfs::lua::TableLength_616000);
NFS_DIAGNOSTIC_CODE(0x00616000, nfs::lua::TableLength_616000);
NFS_BIND_CODE(0x0060c3d0, nfs::lua::ToCount_60c3d0);
NFS_DIAGNOSTIC_CODE(0x0060c3d0, nfs::lua::ToCount_60c3d0);
