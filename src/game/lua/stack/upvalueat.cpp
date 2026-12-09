#include "game/lua/memory/closure.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::lua {

// Native state/index/number/output arrive in EAX/EDX/ESI/EDI, with no stack words.
NFS_TAKES_EAX_ESI_EDI_EDX_CDECL __attribute__((naked, noipa))
const char* Upvalue_606130(unsigned char*, int, void**, int) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %0,%%eax\n\tcall *%%eax\n\tlea 16(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -16\n\tret"
                 :: "i"(&Closure::ResolveUpvalue));
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00606130, nfs::lua::Upvalue_606130);
NFS_DIAGNOSTIC_CODE(0x00606130, nfs::lua::Upvalue_606130);
