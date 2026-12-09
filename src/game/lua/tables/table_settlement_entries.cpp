#include "game/lua/tables/table_settlement.h"
#include "core/hook.h"

namespace nfs::lua {
Value* __attribute__((naked, noipa)) TableSettlement::Apply(ValueStack*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&ApplyIncoming) : "memory");
}
void __attribute__((naked, noipa)) SettleTableContents_6178b0(void*, void*) {
    asm volatile("jmp %P0" :: "i"(&TableSettlement::Apply) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006178b0, nfs::lua::SettleTableContents_6178b0);
NFS_DIAGNOSTIC_CODE(0x006178b0, nfs::lua::SettleTableContents_6178b0);
