#include "game/runtime/locale/conversion_category.h"
#include "core/hook.h"
namespace nfs::runtime {
// Byte writes can alias the original pointer argument; borrow its actual cell.
__attribute__((naked, noipa)) void LocaleConversionCategory::NormalizeGrouping(char*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[normalize]\n\t"
        "addl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [normalize] "i"(&LocaleConversionCategory::NormalizeIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007e17b0, nfs::runtime::LocaleConversionCategory::InstallNumeric);
NFS_DIAGNOSTIC_CODE(0x007e17b0, nfs::runtime::LocaleConversionCategory::InstallNumeric);
NFS_BIND_CODE(0x007e1b90, nfs::runtime::LocaleConversionCategory::InstallMonetary);
NFS_DIAGNOSTIC_CODE(0x007e1b90, nfs::runtime::LocaleConversionCategory::InstallMonetary);
NFS_BIND_CODE(0x007e1f10, nfs::runtime::LocaleConversionCategory::NormalizeGrouping);
NFS_DIAGNOSTIC_CODE(0x007e1f10, nfs::runtime::LocaleConversionCategory::NormalizeGrouping);

// Numeric and monetary grouping use the same byte normalization contract.
NFS_BIND_CODE(0x007e1a70, nfs::runtime::LocaleConversionCategory::NormalizeGrouping);
NFS_DIAGNOSTIC_CODE(0x007e1a70, nfs::runtime::LocaleConversionCategory::NormalizeGrouping);
