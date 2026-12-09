#include "game/runtime/locale/daylight_transitions.h"
#include "core/hook.h"

namespace nfs::runtime {
__attribute__((naked, noipa)) int DaylightTransitionRules::Contains(const TimeFields*) {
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
        "call %P[body]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [body] "i"(&DaylightTransitionRules::ContainsIncoming) : "memory");
}

__attribute__((naked, noipa)) void DaylightTransitionRules::PublishTransition(
    int, int, int, int, int, int, int, int, int, int, int) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i"(&DaylightTransitionRules::PublishIncoming) : "memory");
}
} // namespace nfs::runtime

NFS_BIND_CODE(0x007dc550, nfs::runtime::DaylightTransitionRules::Contains);
NFS_DIAGNOSTIC_CODE(0x007dc550, nfs::runtime::DaylightTransitionRules::Contains);
NFS_BIND_CODE(0x007dc820, nfs::runtime::DaylightTransitionRules::PublishTransition);
NFS_DIAGNOSTIC_CODE(0x007dc820, nfs::runtime::DaylightTransitionRules::PublishTransition);
