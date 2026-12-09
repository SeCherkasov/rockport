#include "game/sim/manager_interfaces.h"

#include "core/hook.h"

namespace nfs::sim {
struct ManagerInterfaceEntries {
    static void* InitializeTime(void* storage, void* const volatile* actualRegistry) {
        void* const registry = *actualRegistry;
        return TimeManagerInterface::Initialize(storage, registry);
    }
    static void* InitializeState(void* storage, void* const volatile* actualRegistry) {
        void* const registry = *actualRegistry;
        return StateManagerInterface::Initialize(storage, registry);
    }
    static void* InitializeGameState(void* storage, void* const volatile* actualRegistry) {
        void* const registry = *actualRegistry;
        return GameStateInterface::Initialize(storage, registry);
    }
    static void* DeleteTime(TimeManagerInterface* link, const volatile unsigned* flags) {
        return link->DeleteArgument(*flags);
    }
    static void* DeleteState(StateManagerInterface* link, const volatile unsigned* flags) {
        return link->DeleteArgument(*flags);
    }
    static void* DeleteGameState(GameStateInterface* link, const volatile unsigned* flags) {
        return link->DeleteArgument(*flags);
    }
};
unsigned TimeManager_Key() { return TimeManagerInterface::Key(); }
unsigned StateManager_Key() { return StateManagerInterface::Key(); }
unsigned GameState_Key() { return GameStateInterface::Key(); }
__attribute__((naked)) void* NFS_THISCALL TimeManager_Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&ManagerInterfaceEntries::InitializeTime));
}
__attribute__((naked)) void* NFS_THISCALL StateManager_Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&ManagerInterfaceEntries::InitializeState));
}
__attribute__((naked)) void* NFS_THISCALL GameState_Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&ManagerInterfaceEntries::InitializeGameState));
}
void* NFS_THISCALL TimeManager_Release(void* storage) {
    return static_cast<TimeManagerInterface*>(storage)->Release();
}
void* NFS_THISCALL StateManager_Release(void* storage) {
    return static_cast<StateManagerInterface*>(storage)->Release();
}
void* NFS_THISCALL GameState_Release(void* storage) {
    return static_cast<GameStateInterface*>(storage)->Release();
}
__attribute__((naked)) void* NFS_THISCALL TimeManager_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&ManagerInterfaceEntries::DeleteTime));
}
__attribute__((naked)) void* NFS_THISCALL StateManager_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&ManagerInterfaceEntries::DeleteState));
}
__attribute__((naked)) void* NFS_THISCALL GameState_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&ManagerInterfaceEntries::DeleteGameState));
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006e8280, nfs::sim::TimeManager_Key);
NFS_DIAGNOSTIC_CODE(0x006e8280, nfs::sim::TimeManager_Key);
NFS_BIND_CODE(0x006e82a0, nfs::sim::TimeManager_Initialize);
NFS_DIAGNOSTIC_CODE(0x006e82a0, nfs::sim::TimeManager_Initialize);
NFS_BIND_CODE(0x006e8290, nfs::sim::TimeManager_Release);
NFS_DIAGNOSTIC_CODE(0x006e8290, nfs::sim::TimeManager_Release);
NFS_BIND_CODE(0x006e82d0, nfs::sim::TimeManager_Delete);
NFS_DIAGNOSTIC_CODE(0x006e82d0, nfs::sim::TimeManager_Delete);
NFS_BIND_CODE(0x006200e0, nfs::sim::StateManager_Key);
NFS_DIAGNOSTIC_CODE(0x006200e0, nfs::sim::StateManager_Key);
NFS_BIND_CODE(0x006e8300, nfs::sim::StateManager_Initialize);
NFS_DIAGNOSTIC_CODE(0x006e8300, nfs::sim::StateManager_Initialize);
NFS_BIND_CODE(0x006e82f0, nfs::sim::StateManager_Release);
NFS_DIAGNOSTIC_CODE(0x006e82f0, nfs::sim::StateManager_Release);
NFS_BIND_CODE(0x006e8330, nfs::sim::StateManager_Delete);
NFS_DIAGNOSTIC_CODE(0x006e8330, nfs::sim::StateManager_Delete);
NFS_BIND_CODE(0x006e9970, nfs::sim::GameState_Key);
NFS_DIAGNOSTIC_CODE(0x006e9970, nfs::sim::GameState_Key);
NFS_BIND_CODE(0x006edc20, nfs::sim::GameState_Initialize);
NFS_DIAGNOSTIC_CODE(0x006edc20, nfs::sim::GameState_Initialize);
NFS_BIND_CODE(0x006edc00, nfs::sim::GameState_Release);
NFS_DIAGNOSTIC_CODE(0x006edc00, nfs::sim::GameState_Release);
NFS_BIND_CODE(0x006edc70, nfs::sim::GameState_Delete);
NFS_DIAGNOSTIC_CODE(0x006edc70, nfs::sim::GameState_Delete);
