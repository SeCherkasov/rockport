#include "game/lua/state/protected_calls.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
int __attribute__((naked, noipa)) RunProtected_6069c0(void*, void*, void*) {
    asm volatile("jmp %P0" :: "i"(&ProtectedCalls::Run) : "memory");
}
int __attribute__((naked, noipa)) ProtectedCall_615180(void*, void*, void*, int, int) {
    asm volatile("jmp %P0" :: "i"(&ProtectedCalls::Call) : "memory");
}
void NFS_THISCALL __attribute__((naked, noipa)) RestoreStackLimit_60b730(void*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ProtectedCalls::RestoreStackLimit) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006069c0, nfs::lua::RunProtected_6069c0);
NFS_DIAGNOSTIC_CODE(0x006069c0, nfs::lua::RunProtected_6069c0);
NFS_BIND_CODE(0x00615180, nfs::lua::ProtectedCall_615180);
NFS_DIAGNOSTIC_CODE(0x00615180, nfs::lua::ProtectedCall_615180);
NFS_BIND_CODE(0x0060b730, nfs::lua::RestoreStackLimit_60b730);
NFS_DIAGNOSTIC_CODE(0x0060b730, nfs::lua::RestoreStackLimit_60b730);
