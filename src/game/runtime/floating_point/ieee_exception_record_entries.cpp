#include "game/runtime/floating_point/ieee_exception_record.h"
#include "core/hook.h"

namespace nfs::runtime {
__attribute__((naked, noipa)) unsigned IeeeExceptionRecord::Raise(
    void*, unsigned*, unsigned, unsigned, const double*, double*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsub $0x18,%%esp\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\tpush -4(%%ebp)\n\t"
        "lea -0x18(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&RaiseIncoming) : "memory");
}
}  // namespace nfs::runtime
NFS_BIND_CODE(0x007da280, nfs::runtime::IeeeExceptionRecord::Raise);
NFS_DIAGNOSTIC_CODE(0x007da280, nfs::runtime::IeeeExceptionRecord::Raise);
