#include "game/lua/state/metamethod_invocation.h"
#include "core/hook.h"

namespace nfs::lua {
Value* __attribute__((naked, noipa)) TryCallMethod_60b780() {
    asm volatile("pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&MetamethodInvocation::ResolveCallable) : "memory");
}
void __attribute__((naked, noipa)) CallTagMethod_6127a0(
    void*, const void*, const void*, const void*) {
    asm volatile("jmp %P0" :: "i"(&MetamethodInvocation::InvokeBinary) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060b780, nfs::lua::TryCallMethod_60b780);
NFS_DIAGNOSTIC_CODE(0x0060b780, nfs::lua::TryCallMethod_60b780);
NFS_BIND_CODE(0x006127a0, nfs::lua::CallTagMethod_6127a0);
NFS_DIAGNOSTIC_CODE(0x006127a0, nfs::lua::CallTagMethod_6127a0);
