#include "game/ai/navigation/traffic_speed_limit.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "core/hook.h"

namespace nfs::ai {
struct TrafficSpeedLimitEntry {
    struct Arguments { volatile float ceiling; volatile float bonus; };
    __attribute__((noipa)) static float Run(AIActionTraffic* action, Arguments* actual) {
        return TrafficSpeedLimit(*action, actual->ceiling, actual->bonus).Compute();
    }
};

__attribute__((naked, noipa)) float NFS_THISCALL AIActionTraffic_ComputeSpeed(void*, float, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [run] "i"(&TrafficSpeedLimitEntry::Run) : "memory");
}
} // namespace nfs::ai

NFS_BIND_CODE(0x00411820, nfs::ai::AIActionTraffic_ComputeSpeed);
NFS_DIAGNOSTIC_CODE(0x00411820, nfs::ai::AIActionTraffic_ComputeSpeed);
