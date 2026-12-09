#include "game/runtime/locale/time_zone_state.h"
#include "core/hook.h"

namespace nfs::runtime {
__attribute__((naked, noipa)) int TimeZoneState::IsDaylight(const TimeFields*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i"(&TimeZoneState::IsDaylightIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007dbfc0, nfs::runtime::TimeZoneState::Initialize);
NFS_DIAGNOSTIC_CODE(0x007dbfc0, nfs::runtime::TimeZoneState::Initialize);
NFS_BIND_CODE(0x007dc0c0, nfs::runtime::TimeZoneState::RefreshRules);
NFS_DIAGNOSTIC_CODE(0x007dc0c0, nfs::runtime::TimeZoneState::RefreshRules);
NFS_BIND_CODE(0x007dc4e0, nfs::runtime::TimeZoneState::IsDaylight);
NFS_DIAGNOSTIC_CODE(0x007dc4e0, nfs::runtime::TimeZoneState::IsDaylight);
