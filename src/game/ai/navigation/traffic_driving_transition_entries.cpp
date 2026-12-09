#include "game/ai/navigation/traffic_driving_transition.h"
#include "game/ai/navigation/aivehicletraffic.h"
#include "core/hook.h"

namespace nfs::ai {
struct TrafficDrivingEntry {
    __attribute__((noipa)) static unsigned Run(AIVehicleTraffic* vehicle,
                                              const volatile unsigned* actual) {
        return TrafficDrivingTransition(*vehicle, *actual).Start();
    }
};
__attribute__((naked, noipa)) unsigned NFS_THISCALL StartTrafficDriving(void*, void*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $0x73c,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [run] "i"(&TrafficDrivingEntry::Run) : "memory");
}
} // namespace nfs::ai
NFS_BIND_CODE(0x00423190, nfs::ai::StartTrafficDriving);
NFS_DIAGNOSTIC_CODE(0x00423190, nfs::ai::StartTrafficDriving);
