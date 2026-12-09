#include "game/lua/state/state_bootstrap.h"
#include "core/hook.h"

namespace nfs::lua {
void StateBootstrap::Initialize(ValueStack*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&InitializeIncoming) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006154e0, nfs::lua::StateBootstrap::Initialize);
NFS_DIAGNOSTIC_CODE(0x006154e0, nfs::lua::StateBootstrap::Initialize);
