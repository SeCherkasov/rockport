#include "game/ai/navigation/traffic_driving_update.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "core/hook.h"

namespace nfs::ai {
struct TrafficDrivingUpdateEntry {
    __attribute__((noipa)) static void Run(AIActionTraffic* action,
                                          volatile float* elapsed) {
        TrafficDrivingUpdate(*action, *elapsed).Update();
    }
};

__attribute__((naked, noipa)) void NFS_THISCALL UpdateTrafficDriving(AIActionTraffic*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [run] "i"(&TrafficDrivingUpdateEntry::Run) : "memory");
}
} // namespace nfs::ai

NFS_BIND_CODE(0x00411cf0, nfs::ai::UpdateTrafficDriving);
NFS_DIAGNOSTIC_CODE(0x00411cf0, nfs::ai::UpdateTrafficDriving);
