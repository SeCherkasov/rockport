#include "game/runtime/locale/time_category.h"
#include "core/hook.h"

namespace nfs::runtime {
// Every provider result may alias the original target pointer cell.
__attribute__((naked, noipa)) int TimeLocaleCategory::Populate(TimeLocale*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[populate]\n\t"
        "addl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [populate] "i"(&TimeLocaleCategory::PopulateIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007e0e90, nfs::runtime::TimeLocaleCategory::Install);
NFS_DIAGNOSTIC_CODE(0x007e0e90, nfs::runtime::TimeLocaleCategory::Install);
NFS_BIND_CODE(0x007e0f30, nfs::runtime::TimeLocaleCategory::Populate);
NFS_DIAGNOSTIC_CODE(0x007e0f30, nfs::runtime::TimeLocaleCategory::Populate);
