#include "game/lua/state/call_preparation.h"
#include "core/hook.h"

namespace nfs::lua {
void* __attribute__((naked, noipa)) Precall_60e7d0(void*, unsigned char*) {
    asm volatile("jmp %P0" :: "i"(&CallPreparation::Open) : "memory");
}
void __attribute__((naked, noipa)) AdjustVarargs_60e5a0() {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
                 :: "i"(&CallPreparation::AdjustArguments) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060e5a0, nfs::lua::AdjustVarargs_60e5a0);
NFS_DIAGNOSTIC_CODE(0x0060e5a0, nfs::lua::AdjustVarargs_60e5a0);
NFS_BIND_CODE(0x0060e7d0, nfs::lua::Precall_60e7d0);
NFS_DIAGNOSTIC_CODE(0x0060e7d0, nfs::lua::Precall_60e7d0);
