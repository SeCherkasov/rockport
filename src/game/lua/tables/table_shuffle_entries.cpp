#include "game/lua/tables/table_shuffle.h"
#include "core/hook.h"

namespace nfs::lua {
int __attribute__((naked, noipa)) Table_Randomize(void*) {
    asm volatile("mov 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&TableShuffle::Run) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00618ac0, nfs::lua::Table_Randomize);
NFS_DIAGNOSTIC_CODE(0x00618ac0, nfs::lua::Table_Randomize);
