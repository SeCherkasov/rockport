#include "game/runtime/locale/calendar_breakdown.h"
#include "core/hook.h"
namespace nfs::runtime {
__attribute__((naked, noipa)) TimeFields* CalendarBreakdown::Local(const int*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&CalendarBreakdown::LocalIncoming) : "memory");
}
__attribute__((naked, noipa)) TimeFields* CalendarBreakdown::Universal(const int*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&CalendarBreakdown::UniversalIncoming) : "memory");
}
}
NFS_BIND_CODE(0x0085dba0, nfs::runtime::CalendarBreakdown::Local);
NFS_DIAGNOSTIC_CODE(0x0085dba0, nfs::runtime::CalendarBreakdown::Local);
NFS_BIND_CODE(0x0085f000, nfs::runtime::CalendarBreakdown::Universal);
NFS_DIAGNOSTIC_CODE(0x0085f000, nfs::runtime::CalendarBreakdown::Universal);
