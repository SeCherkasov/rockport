#include "game/lua/state/call_returns.h"
#include "core/hook.h"

namespace nfs::lua {
void __attribute__((naked, noipa)) CallHook_606c20(void*, int, int) {
    asm volatile("jmp %P0" :: "i"(&CallReturns::InvokeHook) : "memory");
}
void __attribute__((naked, noipa)) Poscall_606d50(void*, int, unsigned char*) {
    asm volatile("jmp %P0" :: "i"(&CallReturns::FinishCall) : "memory");
}
Value* __attribute__((naked, noipa)) CallRetHooks_606cf0() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&CallReturns::RunReturnHooks) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00606c20, nfs::lua::CallHook_606c20);
NFS_DIAGNOSTIC_CODE(0x00606c20, nfs::lua::CallHook_606c20);
NFS_BIND_CODE(0x00606cf0, nfs::lua::CallRetHooks_606cf0);
NFS_DIAGNOSTIC_CODE(0x00606cf0, nfs::lua::CallRetHooks_606cf0);
NFS_BIND_CODE(0x00606d50, nfs::lua::Poscall_606d50);
NFS_DIAGNOSTIC_CODE(0x00606d50, nfs::lua::Poscall_606d50);
