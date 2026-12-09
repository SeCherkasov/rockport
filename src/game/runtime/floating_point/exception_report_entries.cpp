#include "game/runtime/floating_point/exception_report.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {
#define REPORT_FRAME(bytes) \
    "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t" \
    "mov %%esp,%%ebx\n\t.cfi_def_cfa 3,8\n\t" \
    "sub $8,%%esp\n\tand $-16,%%esp\n\tadd $4,%%esp\n\tpush %%ebp\n\t" \
    ".cfi_escape 0x10,0x05,0x02,0x74,0x00\n\t" \
    "mov 4(%%ebx),%%ebp\n\tmov %%ebp,4(%%esp)\n\tmov %%esp,%%ebp\n\t" \
    ".cfi_escape 0x10,0x05,0x02,0x75,0x00\n\tsub $" #bytes ",%%esp\n\t" \
    "mov " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\tmov %%eax,-4(%%ebp)\n\t" \
    "lea -" #bytes "(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t" \
    "push %%eax\n\tlea 8(%%ebx),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t" \
    "mov -4(%%ebp),%%ecx\n\tmov $" NFS_CHECK_NATIVE_STACK_COOKIE_SYMBOL ",%%eax\n\tcall *%%eax\n\t" \
    "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t" \
    "mov %%ebx,%%esp\n\t.cfi_def_cfa 4,8\n\tpop %%ebx\n\t" \
    ".cfi_def_cfa 4,4\n\t.cfi_restore 3\n\tret"

// ST0 crosses the native cookie check without a compiler-generated spill.
__attribute__((naked, noipa)) double FloatingPointExceptionReport::ReportTwo(
    int, int, double, double, int) {
    asm volatile(REPORT_FRAME(0x90) : : [body] "i"(&TwoIncoming) : "memory");
}
__attribute__((naked, noipa)) double FloatingPointExceptionReport::ReportThree(
    int, int, double, double, double, int) {
    asm volatile(REPORT_FRAME(0x90) : : [body] "i"(&ThreeIncoming) : "memory");
}
__attribute__((naked, noipa)) void FloatingPointExceptionReport::ReportRecord(
    int, void*, const unsigned short*) {
    asm volatile(REPORT_FRAME(0xa0) : : [body] "i"(&RecordIncoming) : "memory");
}
#undef REPORT_FRAME
}  // namespace nfs::runtime
NFS_BIND_CODE(0x007da070, nfs::runtime::FloatingPointExceptionReport::ReportTwo);
NFS_DIAGNOSTIC_CODE(0x007da070, nfs::runtime::FloatingPointExceptionReport::ReportTwo);
NFS_BIND_CODE(0x007da170, nfs::runtime::FloatingPointExceptionReport::ReportThree);
NFS_DIAGNOSTIC_CODE(0x007da170, nfs::runtime::FloatingPointExceptionReport::ReportThree);
NFS_BIND_CODE(0x007ded90, nfs::runtime::FloatingPointExceptionReport::ReportRecord);
NFS_DIAGNOSTIC_CODE(0x007ded90, nfs::runtime::FloatingPointExceptionReport::ReportRecord);
