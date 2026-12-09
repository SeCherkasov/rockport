#include "game/runtime/diagnostics/diagnostic_dialog.h"
#include "core/hook.h"

namespace nfs::runtime {
__attribute__((naked, noipa)) int DiagnosticDialog::Show(
    int, const char*, const char*, char*, const char*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&ShowIncoming) : "memory");
}
}  // namespace nfs::runtime
NFS_BIND_CODE(0x007d2ae0, nfs::runtime::DiagnosticDialog::Show);
NFS_DIAGNOSTIC_CODE(0x007d2ae0, nfs::runtime::DiagnosticDialog::Show);
NFS_BIND_CODE(0x007d2310, nfs::runtime::DiagnosticDialog::Break);
NFS_DIAGNOSTIC_CODE(0x007d2310, nfs::runtime::DiagnosticDialog::Break);
