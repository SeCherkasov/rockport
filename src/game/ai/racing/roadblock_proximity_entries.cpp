#include "game/ai/racing/roadblock_proximity.h"
#include "core/hook.h"

namespace nfs::ai {
struct RoadblockProximityEntry {
    __attribute__((noipa)) static long double Run(RoadblockProximityState* state,
                                                 ProximityArguments* arguments) {
        return RoadblockProximity(*state, *arguments).Measure();
    }
};
// The three original words stay mutable through all callbacks and output stores.
__attribute__((naked, noipa)) long double NFS_THISCALL MeasureRoadblockProximity(
    void*, unsigned, float*, void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : [body] "i"(&RoadblockProximityEntry::Run) : "memory");
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0042bd00, nfs::ai::MeasureRoadblockProximity);
NFS_DIAGNOSTIC_CODE(0x0042bd00, nfs::ai::MeasureRoadblockProximity);
