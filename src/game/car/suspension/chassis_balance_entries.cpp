#include "game/car/suspension/chassis_balance.h"
#include "core/hook.h"
#include <cstdint>

namespace nfs::car {
long double NFS_THISCALL Chassis::CalculateUndersteerEntry(void* wheelList) {
    const auto chassis = reinterpret_cast<std::uintptr_t>(wheelList) - 0x4cu;
    return reinterpret_cast<Chassis*>(chassis)->CalculateUndersteerFactor();
}
void PlaceCenterOfGravityBorrowed(Chassis* self, CenterOfGravityArguments* arguments) {
    self->PlaceCenterOfGravity(*arguments);
}
__attribute__((naked, noipa))
void NFS_THISCALL Chassis::PlaceCenterOfGravityEntry(void*, float, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&PlaceCenterOfGravityBorrowed) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x0068d340, nfs::car::Chassis::CalculateUndersteerEntry);
NFS_DIAGNOSTIC_CODE(0x0068d340, nfs::car::Chassis::CalculateUndersteerEntry);
NFS_BIND_CODE(0x0068d800, nfs::car::Chassis::PlaceCenterOfGravityEntry);
NFS_DIAGNOSTIC_CODE(0x0068d800, nfs::car::Chassis::PlaceCenterOfGravityEntry);
