#include "game/car/suspension/chassis_state.h"
#include "core/hook.h"

namespace nfs::car {
void GatherChassisStateBorrowed(Chassis* self, ChassisStateArguments* arguments) {
    self->GatherState(*arguments);
}
__attribute__((naked, noipa))
void NFS_THISCALL Chassis::GatherStateEntry(void*, float, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&GatherChassisStateBorrowed) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x0069d4d0, nfs::car::Chassis::GatherStateEntry);
NFS_DIAGNOSTIC_CODE(0x0069d4d0, nfs::car::Chassis::GatherStateEntry);
