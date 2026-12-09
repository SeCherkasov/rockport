#include "game/car/suspension/suspension_spline_step.h"
#include "core/hook.h"

namespace nfs::car {
void SimulateSplineBorrowed(SuspensionSpline* self, SuspensionStepArgument* step) {
    self->SimulateStep(*step);
}
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionSpline::SimulateStepEntry(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SimulateSplineBorrowed) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006b34a0, nfs::car::SuspensionSpline::SimulateStepEntry);
NFS_DIAGNOSTIC_CODE(0x006b34a0, nfs::car::SuspensionSpline::SimulateStepEntry);
