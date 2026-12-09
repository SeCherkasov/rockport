#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/pursuit/roadblock_layout.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
// The gate precedes both the actual saved ESI cell and capacity capture.
__attribute__((naked)) cop::RoadblockLayout* PickRoadblockLayoutEntry(float, int, unsigned) {
    asm volatile(
        "movb 12(%%esp),%%al\n\tflds %c[best]\n\txor %%edx,%%edx\n\t"
        "test %%al,%%al\n\tmov $%c[second],%%ecx\n\tjne 1f\n\t"
        "mov $%c[first],%%ecx\n\t1: flds (%%ecx)\n\t"
        "fcomps %c[threshold]\n\tfnstsw %%ax\n\ttestb $65,%%ah\n\tjne 2f\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 12(%%esp),%%esi\n\t"
        "lea 16(%%esp),%%eax\n\tlea 8(%%esp),%%edx\n\t"
        "sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\tfstpt (%%esp)\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[walk]\n\tadd $28,%%esp\n\t.cfi_adjust_cfa_offset -28\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret\n\t"
        "2: fstp %%st(0)\n\tmov %%edx,%%eax\n\tret"
        : : [walk] "i"(&cop::RoadblockLayoutSelection::Walk),
            [first] "i"(cop::roadblock_layout_data::standardAddress),
            [second] "i"(cop::roadblock_layout_data::spikesAddress),
            [best] "i"(NFS_AT(rdata_00890CD8)),
            [threshold] "i"(NFS_AT(earlySharedFloat0p1)));
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004063D0, nfs::ai::PickRoadblockLayoutEntry);
NFS_DIAGNOSTIC_CODE(0x004063D0, nfs::ai::PickRoadblockLayoutEntry);
