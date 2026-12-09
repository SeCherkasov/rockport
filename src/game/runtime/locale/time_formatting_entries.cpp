#include "game/runtime/locale/time_formatting.h"
#include "core/hook.h"

namespace nfs::runtime {
// Borrow the caller's original argument cells, including writable cursor words.
__attribute__((naked, noipa)) int TimeFormatting::ExpandSpecifier(TimeFormattingContext*, char, const TimeFields*, char**, unsigned*, const TimeLocale*, int) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[worker]\n\t"
        "addl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [worker] "i"(&TimeFormatting::ExpandIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007dfe40, nfs::runtime::TimeFormatting::ExpandSpecifier);
NFS_DIAGNOSTIC_CODE(0x007dfe40, nfs::runtime::TimeFormatting::ExpandSpecifier);
