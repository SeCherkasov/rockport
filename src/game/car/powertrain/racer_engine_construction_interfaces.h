#pragma once
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/registered_interface.h"
#include <cstddef>

namespace nfs::car {
// Borrowed prefixes used during construction; no ownership of these objects.
struct __attribute__((may_alias)) RacerRegistryObject {
    unsigned char unk_00[0x10];
    volatile unsigned registryStart;
};
struct __attribute__((may_alias)) RacerConstructionSource {
    unsigned unk_00;
    RacerRegistryObject* volatile object;
    void* ListenerRegistry() {
        RacerRegistryObject* const held = object;
        return held ? const_cast<unsigned*>(&held->registryStart) : nullptr;
    }
};
struct RacerRatingOwnerTable {
    unsigned char unk_00[0x44];
    attrib::CollectionHandle* (NFS_THISCALL *vehicleCollection)(void*);
};
struct __attribute__((may_alias)) RacerConstructionOwner {
    void* volatile table;
    void* volatile registry;
    attrib::CollectionHandle* VehicleCollection() {
        auto* const heldTable = static_cast<RacerRatingOwnerTable*>(table);
        return heldTable->vehicleCollection(this);
    }
};
struct __attribute__((may_alias)) RacerConstructionTireRecord {
    unsigned char unk_00[0x10];
    volatile float unk_10;
};
static_assert(offsetof(RacerRegistryObject, registryStart) == 0x10);
static_assert(offsetof(RacerConstructionSource, object) == 4);
static_assert(offsetof(RacerConstructionOwner, registry) == 4);
static_assert(offsetof(RacerRatingOwnerTable, vehicleCollection) == 0x44);
static_assert(offsetof(RacerConstructionTireRecord, unk_10) == 0x10);
}  // namespace nfs::car
