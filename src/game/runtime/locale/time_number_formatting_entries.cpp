#include "game/runtime/locale/time_number_formatting.h"
#include "core/hook.h"

namespace nfs::runtime {
// Cdecl5: preserve writable original formals and the EBP-4 written count.
__attribute__((naked, noipa)) unsigned TimeNumberFormatting::Write(
    int, int, char**, unsigned*, int) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $4,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "leal -4(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[worker]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [worker] "i"(&TimeNumberFormatting::WriteIncoming) : "memory");
}
// Cdecl3: the two cursors and held byte occupy their native 12-byte scratch.
__attribute__((naked, noipa)) unsigned TimeNumberFormatting::WriteUnpadded(
    int, char**, unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $12,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "leal -12(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[worker]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [worker] "i"(&TimeNumberFormatting::WriteDigitsIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007e0470, nfs::runtime::TimeNumberFormatting::Write);
NFS_DIAGNOSTIC_CODE(0x007e0470, nfs::runtime::TimeNumberFormatting::Write);
NFS_BIND_CODE(0x007e0520, nfs::runtime::TimeNumberFormatting::WriteUnpadded);
NFS_DIAGNOSTIC_CODE(0x007e0520, nfs::runtime::TimeNumberFormatting::WriteUnpadded);
