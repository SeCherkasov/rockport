#include "game/car/suspension/suspension_wheel.h"
#include "core/hook.h"

namespace nfs::car {
unsigned char PlaceWheelBorrowed(SuspensionWheel* self, WheelPlacementArguments* arguments) {
    return self->PlaceContact(*arguments);
}
__attribute__((naked, noipa))
unsigned char NFS_THISCALL SuspensionWheel::PlaceContactEntry(void*, const void*, const void*,
    const void*, const void*, unsigned, unsigned, unsigned, unsigned, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $36"
                 :: "i"(&PlaceWheelBorrowed) : "memory");
}
} // namespace nfs::car
NFS_BIND_CODE(0x00671530, nfs::car::SuspensionWheel::PlaceContactEntry);
NFS_DIAGNOSTIC_CODE(0x00671530, nfs::car::SuspensionWheel::PlaceContactEntry);
