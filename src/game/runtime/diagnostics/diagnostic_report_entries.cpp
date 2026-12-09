#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "platform/native_stack_guard.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {
// EBP and the probed reservation keep the native hook output at S-0x24.
// That word has no native initializer: transport its bits before C++ reads it,
// while leaving callbacks the original output-cell address. No fallback value.
__attribute__((naked, noipa)) int DiagnosticReport::Report(
    int, const char*, int, const char*, const char*, ...) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "sub $0x18,%%esp\n\tmov $0x303c,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "mov " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\tmov %%eax,-0x24(%%ebp)\n\t"
        "push %%ebx\n\t.cfi_offset 3,-12384\n\t"
        "push %%esi\n\t.cfi_offset 6,-12388\n\t"
        "push %%edi\n\t.cfi_offset 7,-12392\n\t"
        "and $-16,%%esp\n\t"
        "push -0x20(%%ebp)\n\tlea -0x20(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea -0x3028(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov -0x24(%%ebp),%%ecx\n\tcall " NFS_CHECK_NATIVE_STACK_COOKIE_SYMBOL "\n\t"
        "lea -0x3060(%%ebp),%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&RunIncoming) : "memory");
}
}  // namespace nfs::runtime
NFS_BIND_CODE(0x007d2670, nfs::runtime::DiagnosticReport::Report);
NFS_DIAGNOSTIC_CODE(0x007d2670, nfs::runtime::DiagnosticReport::Report);
