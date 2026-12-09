#include "game/lua/debug/value_diagnostics.h"
#include "core/hook.h"

namespace nfs::lua {
// getobjname receives its frame in EBX and borrows the two original cdecl cells.
const char* __attribute__((naked, noipa)) DescribeValueOrigin(int, const char**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 : : "i"(&ValueDiagnostics::DescribeIncoming) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x0060b480, nfs::lua::DescribeValueOrigin);
NFS_DIAGNOSTIC_CODE(0x0060b480, nfs::lua::DescribeValueOrigin);
NFS_BIND_CODE(0x0060b630, nfs::lua::ValueDiagnostics::RaiseTypeError);
NFS_DIAGNOSTIC_CODE(0x0060b630, nfs::lua::ValueDiagnostics::RaiseTypeError);
