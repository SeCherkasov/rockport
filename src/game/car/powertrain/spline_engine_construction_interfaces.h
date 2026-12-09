#pragma once
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/registered_interface.h"
#include <cstddef>

namespace nfs::car {
// Borrowed prefixes used during construction; no ownership of these objects.
struct __attribute__((may_alias)) SplineRegistryObject {
    unsigned char unk_00[0x10];
    volatile unsigned registryStart;
};
struct __attribute__((may_alias)) SplineConstructionSource {
    unsigned unk_00;
    SplineRegistryObject* volatile object;
    void* ListenerRegistry() {
        SplineRegistryObject* const held = object;
        return held ? const_cast<unsigned*>(&held->registryStart) : nullptr;
    }
};
struct SplineConstructionOwner;
struct SplineConstructionOwnerTable {
    void* unk_00[17];
    attrib::CollectionHandle* NFS_THISCALL (*vehicleCollection)(SplineConstructionOwner*);
};
struct __attribute__((may_alias)) SplineConstructionOwner {
    SplineConstructionOwnerTable* volatile table;
    void* volatile registry;
    attrib::CollectionHandle* VehicleCollection() { return table->vehicleCollection(this); }
};
static_assert(offsetof(SplineRegistryObject, registryStart) == 0x10);
static_assert(offsetof(SplineConstructionSource, object) == 4);
static_assert(offsetof(SplineConstructionOwner, registry) == 4);
static_assert(offsetof(SplineConstructionOwnerTable, vehicleCollection) == 0x44);
}  // namespace nfs::car
