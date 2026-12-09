#include "game/sim/vehicle_cache_interface.h"

#include "core/hook.h"

namespace nfs::sim {
struct VehicleCacheInterfaceEntries {
    static void* Initialize(void* storage, void* const volatile* actualRegistry) {
        void* const registry = *actualRegistry;
        return VehicleCacheInterface::Initialize(storage, registry);
    }
    static void* Delete(VehicleCacheInterface* link, const volatile unsigned* flags) {
        return link->DeleteArgument(*flags);
    }
};
unsigned VehicleCache_Key() { return VehicleCacheInterface::Key(); }
void* NFS_THISCALL VehicleCache_RegisterMembership(void* token) {
    return VehicleCacheInterface::RegisterMembership(token);
}
unsigned* NFS_THISCALL VehicleCache_ReleaseMembership(void* token) {
    return VehicleCacheInterface::ReleaseMembership(token);
}
__attribute__((naked)) unsigned* NFS_THISCALL VehicleCache_ReleaseMembershipAlias(void*) {
    asm volatile("jmp %P0" :: "i"(&VehicleCache_ReleaseMembership));
}
__attribute__((naked)) void* NFS_THISCALL VehicleCache_Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&VehicleCacheInterfaceEntries::Initialize));
}
void* NFS_THISCALL VehicleCache_Release(void* storage) {
    return static_cast<VehicleCacheInterface*>(storage)->Release();
}
__attribute__((naked)) void* NFS_THISCALL VehicleCache_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&VehicleCacheInterfaceEntries::Delete));
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x00404030, nfs::sim::VehicleCache_Key);
NFS_DIAGNOSTIC_CODE(0x00404030, nfs::sim::VehicleCache_Key);
NFS_BIND_CODE(0x00425300, nfs::sim::VehicleCache_RegisterMembership);
NFS_DIAGNOSTIC_CODE(0x00425300, nfs::sim::VehicleCache_RegisterMembership);
NFS_BIND_CODE(0x004258d0, nfs::sim::VehicleCache_ReleaseMembership);
NFS_DIAGNOSTIC_CODE(0x004258d0, nfs::sim::VehicleCache_ReleaseMembership);
NFS_BIND_CODE(0x0042d3a0, nfs::sim::VehicleCache_ReleaseMembershipAlias);
NFS_DIAGNOSTIC_CODE(0x0042d3a0, nfs::sim::VehicleCache_ReleaseMembershipAlias);
NFS_BIND_CODE(0x0042e340, nfs::sim::VehicleCache_Initialize);
NFS_DIAGNOSTIC_CODE(0x0042e340, nfs::sim::VehicleCache_Initialize);
NFS_BIND_CODE(0x0042e310, nfs::sim::VehicleCache_Release);
NFS_DIAGNOSTIC_CODE(0x0042e310, nfs::sim::VehicleCache_Release);
NFS_BIND_CODE(0x0042e3a0, nfs::sim::VehicleCache_Delete);
NFS_DIAGNOSTIC_CODE(0x0042e3a0, nfs::sim::VehicleCache_Delete);
