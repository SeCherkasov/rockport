#include "game/ai/pursuit/box_in_formation.h"
#include "core/hook.h"

namespace nfs::ai {
// Two original formals: the second changes from provider/vehicle to F32 scratch.
// Only these fronts transport the actual physical incoming cells.
BoxInFormation* NFS_THISCALL BoxInFormation::Construct(BoxInFormation*, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: [run] "i" (&ExecuteConstruction) : "eax", "ecx", "edx", "memory", "cc");
}
void NFS_THISCALL BoxInFormation::Step(BoxInFormation*, unsigned, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: [run] "i" (&ExecuteStep) : "eax", "ecx", "edx", "memory", "cc");
}
void BoxInFormation::ExecuteStep(BoxInFormation* owner, volatile unsigned* arguments) {
    owner->UpdateWeights(arguments);
}
float NFS_THISCALL BoxFormationFinisherTime(BoxInFormation* owner) {
    return owner->FinisherTime();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0043f1a0, nfs::ai::BoxInFormation::Construct);
NFS_DIAGNOSTIC_CODE(0x0043f1a0, nfs::ai::BoxInFormation::Construct);
NFS_BIND_CODE(0x0042f630, nfs::ai::BoxInFormation::Step);
NFS_DIAGNOSTIC_CODE(0x0042f630, nfs::ai::BoxInFormation::Step);
NFS_BIND_CODE(0x0043f4d0, nfs::ai::BoxFormationFinisherTime);
NFS_DIAGNOSTIC_CODE(0x0043f4d0, nfs::ai::BoxFormationFinisherTime);
