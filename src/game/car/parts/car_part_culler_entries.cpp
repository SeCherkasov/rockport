#include "game/car/parts/car_part_culler.h"
#include "core/hook.h"

namespace nfs::car {
void InitializePartBorrowed(CarPartCuller* self,
                            CarPartCuller::InitializationArguments* arguments) {
    self->InitializePart(*arguments);
}

__attribute__((naked, noipa))
void NFS_THISCALL CarPartCuller::InitializePartEntry(void*, unsigned, const float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&InitializePartBorrowed) : "memory");
}
unsigned char NFS_THISCALL CarPartCuller::PartVisibilityEntry(void* self, unsigned index) {
    return static_cast<CarPartCuller*>(self)->PartVisibility(index);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00737000, nfs::car::CarPartCuller::InitializePartEntry);
NFS_DIAGNOSTIC_CODE(0x00737000, nfs::car::CarPartCuller::InitializePartEntry);
NFS_BIND_CODE(0x00736fe0, nfs::car::CarPartCuller::PartVisibilityEntry);
NFS_DIAGNOSTIC_CODE(0x00736fe0, nfs::car::CarPartCuller::PartVisibilityEntry);
