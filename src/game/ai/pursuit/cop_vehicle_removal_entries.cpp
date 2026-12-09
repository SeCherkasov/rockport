#include "game/ai/pursuit/cop_vehicle_removal.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
// Keep the named native save cells and their late restoration around the
// C++ stages. Hold the initial table before EDI and the key table before EBX.
__attribute__((naked)) unsigned NFS_THISCALL RemoveCopVehicleEntry(void*, void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "mov 12(%%esp),%%esi\n\tmov (%%esi),%%eax\n\tmov %%ecx,%%ebp\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "mov %%eax,%%edi\n\t"
        "mov (%%esi),%%eax\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-20\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P1\n\tadd $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "mov %%eax,%%ecx\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "mov (%%ecx),%%eax\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "dec %%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "mov %%eax,(%%ecx)\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "ret $4"
        : : "i"(&cop::VehicleRemoval::Detach), "i"(&cop::VehicleRemoval::Reset));
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00406450, nfs::ai::RemoveCopVehicleEntry);
NFS_DIAGNOSTIC_CODE(0x00406450, nfs::ai::RemoveCopVehicleEntry);
