#include "game/ai/pursuit/cop_manager_spawn.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "core/hook.h"

namespace nfs::ai {
struct CopSpawnEntries {
    __attribute__((noipa)) static unsigned Pursuit(
        AICopManager* manager, void* const volatile& pursuit) {
        return manager->SpawnPursuitVehicleArgument(pursuit);
    }
    __attribute__((noipa)) static unsigned Now(
        AICopManager* manager, void* const volatile& subject) {
        return manager->SpawnCopCarNowArgument(subject);
    }
    __attribute__((noipa)) static unsigned Named(
        AICopManager* manager, cop::NamedSpawnArguments& arguments) {
        return manager->SpawnVehicleByNameArgument(arguments);
    }
};

// LEA precedes either PUSH: each body borrows the caller's actual cells.
__attribute__((naked, noipa)) unsigned NFS_THISCALL SpawnPursuitCar_42ea90(
    [[maybe_unused]] void* self, [[maybe_unused]] void* pursuit) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&CopSpawnEntries::Pursuit) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL AICopManager_SpawnCopCarNow(
    [[maybe_unused]] void* self, [[maybe_unused]] void* subject) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&CopSpawnEntries::Now) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL SpawnByName_431460(
    [[maybe_unused]] void* self, [[maybe_unused]] void* pursuit,
    [[maybe_unused]] const char* name) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [body] "i"(&CopSpawnEntries::Named) : "memory");
}
}
NFS_BIND_CODE(0x0042ea90, nfs::ai::SpawnPursuitCar_42ea90);
NFS_DIAGNOSTIC_CODE(0x0042ea90, nfs::ai::SpawnPursuitCar_42ea90);
NFS_BIND_CODE(0x00426960, nfs::ai::AICopManager_SpawnCopCarNow);
NFS_DIAGNOSTIC_CODE(0x00426960, nfs::ai::AICopManager_SpawnCopCarNow);
NFS_BIND_CODE(0x00431460, nfs::ai::SpawnByName_431460);
NFS_DIAGNOSTIC_CODE(0x00431460, nfs::ai::SpawnByName_431460);
