#pragma once

#include "game/sim/registered_interface.h"

namespace nfs::sim {
struct VehicleCacheInterfaceEntries;
// The membership routines receive an address token eight bytes beyond this
// link. They never read or write a separate member at that address.
struct __attribute__((may_alias)) VehicleCacheInterface : RegisteredInterface {
    static unsigned Key();
    static VehicleCacheInterface* Initialize(void* storage, void* registry);
    void* Release();
    static void NFS_THISCALL ReleaseStorage(void* storage);
    VehicleCacheInterface* Delete(unsigned flags);

    void* MembershipToken() const {
        return reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 8u);
    }
    static void* RegisterMembership(void* token);
    static unsigned* ReleaseMembership(void* token);

private:
    friend struct VehicleCacheInterfaceEntries;
    VehicleCacheInterface* DeleteArgument(const volatile unsigned& flags);
};
static_assert(sizeof(VehicleCacheInterface) == 8);
static_assert(offsetof(VehicleCacheInterface, table) == 0);
static_assert(offsetof(VehicleCacheInterface, registry) == 4);
}  // namespace nfs::sim
