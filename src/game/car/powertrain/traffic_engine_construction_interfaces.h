#pragma once
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/registered_interface.h"
#include <cstddef>

namespace nfs::car {
// Borrowed prefixes used during construction; no ownership of these objects.
struct __attribute__((may_alias)) TrafficRegistryObject {
    unsigned char unk_00[0x10];
    volatile unsigned registryStart;
};
struct __attribute__((may_alias)) TrafficConstructionSource {
    unsigned unk_00;
    TrafficRegistryObject* volatile object;
    void* ListenerRegistry() {
        TrafficRegistryObject* const held = object;
        return held ? const_cast<unsigned*>(&held->registryStart) : nullptr;
    }
};
struct TrafficConstructionOwner;
struct TrafficConstructionOwnerTable {
    void* unk_00[17];
    attrib::CollectionHandle* NFS_THISCALL (*vehicleCollection)(TrafficConstructionOwner*);
};
struct __attribute__((may_alias)) TrafficConstructionOwner {
    TrafficConstructionOwnerTable* volatile table;
    void* volatile registry;
    attrib::CollectionHandle* VehicleCollection() { return table->vehicleCollection(this); }
};
static_assert(offsetof(TrafficRegistryObject, registryStart) == 0x10);
static_assert(offsetof(TrafficConstructionSource, object) == 4);
static_assert(offsetof(TrafficConstructionOwner, registry) == 4);
static_assert(offsetof(TrafficConstructionOwnerTable, vehicleCollection) == 0x44);
}  // namespace nfs::car
