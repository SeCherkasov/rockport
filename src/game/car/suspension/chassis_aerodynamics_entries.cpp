#include "game/car/suspension/chassis_aerodynamics.h"
#include "core/hook.h"

namespace nfs::car {
void ApplyAerodynamicsBorrowed(Chassis* self, AerodynamicArguments* arguments) {
    self->ApplyAerodynamics(*arguments);
}
__attribute__((naked, noipa))
void NFS_THISCALL Chassis::ApplyAerodynamicsEntry(
    void*, const void*, float, float, float, float, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $24"
                 :: "i"(&ApplyAerodynamicsBorrowed) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x0068d8e0, nfs::car::Chassis::ApplyAerodynamicsEntry);
NFS_DIAGNOSTIC_CODE(0x0068d8e0, nfs::car::Chassis::ApplyAerodynamicsEntry);
