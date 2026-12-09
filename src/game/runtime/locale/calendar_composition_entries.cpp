#include "game/runtime/locale/calendar_composition.h"
#include "core/hook.h"
namespace nfs::runtime {
__attribute__((naked, noipa)) int CalendarComposition::Compose(TimeFields*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&CalendarComposition::ComposeIncoming) : "memory");
}
}
NFS_BIND_CODE(0x0085ecb0, nfs::runtime::CalendarComposition::Local);
NFS_DIAGNOSTIC_CODE(0x0085ecb0, nfs::runtime::CalendarComposition::Local);
NFS_BIND_CODE(0x0085ecf0, nfs::runtime::CalendarComposition::Compose);
NFS_DIAGNOSTIC_CODE(0x0085ecf0, nfs::runtime::CalendarComposition::Compose);
