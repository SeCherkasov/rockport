#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::input {

// Observed table-bearing prefixes, composed into the concrete library objects.
// Their remaining virtual operations belong to the concrete implementations.
struct __attribute__((may_alias)) DeviceManagerInterface {
    union { unsigned vtable; unsigned field_0; };

    void Destroy();
    void* Delete(const unsigned& flags);
};

struct __attribute__((may_alias)) DeviceEffectInterface {
    union { unsigned vtable; unsigned field_0; };

    static DeviceEffectInterface* NFS_THISCALL ConstructEntry(DeviceEffectInterface*);
    void Initialize();
    void Destroy();
    void* Delete(const unsigned& flags);
};

static_assert(sizeof(DeviceManagerInterface) == 4);
static_assert(offsetof(DeviceManagerInterface, vtable) == 0);
static_assert(sizeof(DeviceEffectInterface) == 4);
static_assert(offsetof(DeviceEffectInterface, vtable) == 0);
static_assert(offsetof(DeviceEffectInterface, field_0) == 0);

}  // namespace nfs::input
