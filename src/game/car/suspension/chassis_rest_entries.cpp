#include "game/car/suspension/chassis_rest.h"
#include "core/hook.h"

namespace nfs::car {
int StabilizeChassisBorrowed(Chassis* self, ChassisRestArgument* argument) {
    return self->StabilizeAtRest(*argument);
}
__attribute__((naked, noipa))
int NFS_THISCALL Chassis::StabilizeAtRestEntry(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&StabilizeChassisBorrowed) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x0069d120, nfs::car::Chassis::StabilizeAtRestEntry);
NFS_DIAGNOSTIC_CODE(0x0069d120, nfs::car::Chassis::StabilizeAtRestEntry);
