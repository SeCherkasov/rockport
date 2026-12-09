#pragma once

#include <cstddef>

namespace nfs::car {

// 0x00675EA3 and 0x006846FD call the second word of a registry node.
// The seven vehicle makers take one raw stack word, return the full
// pointer in EAX and leave that word for the caller to remove. Other
// registry callbacks have pointer parameters; they do not share this C++ type.
using VehicleFactoryFn = void*(unsigned owner);

// Initializers publish the same record as raw words; this typed view must
// not introduce an aliasing assumption about that storage.
struct __attribute__((may_alias)) FactoryRegistryRecord {
    unsigned key;
    const void* make;
    FactoryRegistryRecord* next;
};

static_assert(offsetof(FactoryRegistryRecord, key) == 0);
static_assert(offsetof(FactoryRegistryRecord, make) == 4);
static_assert(offsetof(FactoryRegistryRecord, next) == 8);
static_assert(sizeof(FactoryRegistryRecord) == 12);

// 0x00675E80: two raw stack words, bare RET; a missing key returns NULL.
// Its physical dispatch forwards the second word to heterogeneous callbacks.
void* CreateFromVehicleRegistry_675e80(unsigned key, unsigned owner);

}  // namespace nfs::car
