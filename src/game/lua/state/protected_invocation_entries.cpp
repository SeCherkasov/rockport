#include "game/lua/state/protected_invocation.h"
#include "core/hook.h"

namespace nfs::lua {
int __attribute__((naked, noipa)) ProtectedCall_618f10(void*, int, int, int) {
    asm volatile("jmp %P0" :: "i"(&ProtectedInvocation::Call) : "memory");
}
void __attribute__((naked, noipa)) Call_613090(void*, void*) {
    asm volatile("jmp %P0" :: "i"(&ProtectedInvocation::InvokeStack) : "memory");
}
void __attribute__((naked, noipa)) CallCFunction_618f80(void*, void**) {
    asm volatile("jmp %P0" :: "i"(&ProtectedInvocation::InvokeHost) : "memory");
}
int __attribute__((naked, noipa)) CallProtected_619010(void*, unsigned, unsigned) {
    asm volatile("jmp %P0" :: "i"(&ProtectedInvocation::CallHost) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00618f10, nfs::lua::ProtectedCall_618f10);
NFS_DIAGNOSTIC_CODE(0x00618f10, nfs::lua::ProtectedCall_618f10);
NFS_BIND_CODE(0x00613090, nfs::lua::Call_613090);
NFS_DIAGNOSTIC_CODE(0x00613090, nfs::lua::Call_613090);
NFS_BIND_CODE(0x00618f80, nfs::lua::CallCFunction_618f80);
NFS_DIAGNOSTIC_CODE(0x00618f80, nfs::lua::CallCFunction_618f80);
NFS_BIND_CODE(0x00619010, nfs::lua::CallProtected_619010);
NFS_DIAGNOSTIC_CODE(0x00619010, nfs::lua::CallProtected_619010);
