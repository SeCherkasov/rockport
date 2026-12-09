#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
struct CopSpawnPositionEntry {
    __attribute__((noipa)) static unsigned char Invoke(
        AICopManager* manager, cop::SpawnPositionArguments& arguments) {
        return manager->FindPursuitSpawnPositionArgument(arguments);
    }
};
// The physical stack cells remain borrowed until their native read sites.
__attribute__((naked)) unsigned char NFS_THISCALL FindSpawnAhead_41eed0(
    [[maybe_unused]] void* self, [[maybe_unused]] void* target,
    [[maybe_unused]] float* spot, [[maybe_unused]] float* heading,
    [[maybe_unused]] unsigned distance) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $16"
                 : : "i"(&CopSpawnPositionEntry::Invoke));
    __builtin_unreachable();
}
struct CopSupportDeploymentEntry {
    __attribute__((noipa)) static unsigned Prepare(AICopManager* manager,
        cop::SupportAssignment* const volatile& argument) {
        return manager->PrepareLeaderSupportArgument(argument);
    }
    __attribute__((noipa)) static unsigned char Heavy(AICopManager* manager,
        cop::SupportDeploymentArguments& arguments) {
        return manager->DeployHeavySupportArgument(arguments);
    }
    __attribute__((noipa)) static unsigned char Leader(AICopManager* manager,
        cop::SupportDeploymentArguments& arguments) {
        return manager->DeployLeaderSupportArgument(arguments);
    }
};
__attribute__((naked)) unsigned char NFS_THISCALL AICopManager_StartHeavySupport(
    [[maybe_unused]] void* self, [[maybe_unused]] void* target,
    [[maybe_unused]] void* assignment) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 : : "i"(&CopSupportDeploymentEntry::Heavy));
    __builtin_unreachable();
}
__attribute__((naked)) unsigned NFS_THISCALL SupportVehicles_41f480(
    [[maybe_unused]] void* self, [[maybe_unused]] void* assignment) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&CopSupportDeploymentEntry::Prepare));
    __builtin_unreachable();
}
__attribute__((naked)) unsigned char NFS_THISCALL AICopManager_StartLeaderSupport(
    [[maybe_unused]] void* self, [[maybe_unused]] void* target,
    [[maybe_unused]] void* assignment) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 : : "i"(&CopSupportDeploymentEntry::Leader));
    __builtin_unreachable();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0041eed0, nfs::ai::FindSpawnAhead_41eed0);
NFS_DIAGNOSTIC_CODE(0x0041eed0, nfs::ai::FindSpawnAhead_41eed0);
NFS_BIND_CODE(0x0041f2e0, nfs::ai::AICopManager_StartHeavySupport);
NFS_DIAGNOSTIC_CODE(0x0041f2e0, nfs::ai::AICopManager_StartHeavySupport);
NFS_BIND_CODE(0x0041f480, nfs::ai::SupportVehicles_41f480);
NFS_DIAGNOSTIC_CODE(0x0041f480, nfs::ai::SupportVehicles_41f480);
NFS_BIND_CODE(0x0041f650, nfs::ai::AICopManager_StartLeaderSupport);
NFS_DIAGNOSTIC_CODE(0x0041f650, nfs::ai::AICopManager_StartLeaderSupport);
