#include "game/sim/world.h"
#include "core/hook.h"

namespace nfs::sim {
struct SimulationWorldEntries {
    static void Initialize(WorldInitialization& arguments) {
        SimulationWorld::InitializeArguments(arguments);
    }
    static void Stream(const WorldStreamingArguments& arguments) {
        SimulationWorld::StreamArguments(arguments);
    }
};
__attribute__((naked)) void InitializeSimulationWorld(unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&SimulationWorldEntries::Initialize));
}
__attribute__((naked)) void StreamSimulationWorld(const float*, bool) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&SimulationWorldEntries::Stream));
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006fc3a0, nfs::sim::InitializeSimulationWorld);
NFS_DIAGNOSTIC_CODE(0x006fc3a0, nfs::sim::InitializeSimulationWorld);
NFS_BIND_CODE(0x006fabb0, nfs::sim::SimulationWorld::Shutdown);
NFS_DIAGNOSTIC_CODE(0x006fabb0, nfs::sim::SimulationWorld::Shutdown);
NFS_BIND_CODE(0x006f1150, nfs::sim::SimulationWorld::Suspend);
NFS_DIAGNOSTIC_CODE(0x006f1150, nfs::sim::SimulationWorld::Suspend);
NFS_BIND_CODE(0x006f1170, nfs::sim::StreamSimulationWorld);
NFS_DIAGNOSTIC_CODE(0x006f1170, nfs::sim::StreamSimulationWorld);
