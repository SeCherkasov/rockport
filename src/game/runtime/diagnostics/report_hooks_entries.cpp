#include "game/runtime/diagnostics/report_hooks.h"
#include "core/hook.h"

namespace nfs::runtime {
__attribute__((naked, noipa)) int ReportHooks::Set(int, void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&SetIncoming) : "memory");
}
}  // namespace nfs::runtime
NFS_BIND_CODE(0x007d2420, nfs::runtime::ReportHooks::Set);
NFS_DIAGNOSTIC_CODE(0x007d2420, nfs::runtime::ReportHooks::Set);
