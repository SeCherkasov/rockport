#include "game/ai/pursuit/cop_manager_vehicle_acquisition.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "core/hook.h"

namespace nfs::ai {
struct VehicleAcquisitionEntry {
    __attribute__((noipa)) static void* Run(AICopManager* owner, volatile unsigned& nameCell) {
        cop::VehicleAcquisition operation(*owner, nameCell);
        return operation.Run();
    }
};

// Keep the original physical word, including its late read and hash overwrite.
__attribute__((naked, noipa)) void* NFS_THISCALL CopVehicle_41ecd0(void*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&VehicleAcquisitionEntry::Run) : "memory");
}

// The normal C++ member has a stack-this word on ELF and implicit ECX on PE.
// Both paths lend their real name word, rather than copying it before the gate.
__attribute__((naked, noipa)) void* AICopManager::FindAvailableVehicle(const char*) {
#if defined(_WIN32)
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&VehicleAcquisitionEntry::Run) : "memory");
#else
    asm volatile("lea 8(%%esp),%%eax\n\tmov 4(%%esp),%%ecx\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&VehicleAcquisitionEntry::Run) : "memory");
#endif
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0041ecd0, nfs::ai::CopVehicle_41ecd0);
NFS_DIAGNOSTIC_CODE(0x0041ecd0, nfs::ai::CopVehicle_41ecd0);
