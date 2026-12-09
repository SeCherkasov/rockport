#include "game/lua/state/metamethod_assignment.h"
#include "core/hook.h"

namespace nfs::lua {
// ESI state, EAX subject, EDX key, ECX value; one original method word.
void __attribute__((naked, noipa)) AssignMetamethod_607fe0(const Value*) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $20,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -20\n\tret"
                 :: "i"(&MetamethodAssignment::Assign) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x00607fe0, nfs::lua::AssignMetamethod_607fe0);
NFS_DIAGNOSTIC_CODE(0x00607fe0, nfs::lua::AssignMetamethod_607fe0);
