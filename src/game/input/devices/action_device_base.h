#pragma once

#include "core/original.h"

#include <cstddef>
#include "game/sim/interface_registry.h"

namespace nfs::input {

struct __attribute__((may_alias)) ActionRow {
    unsigned kind;
    unsigned hash;
    float* previous;
    float* current;
};

// Shared action-frame prefix with an owned interface registry.
struct __attribute__((may_alias)) ActionDeviceBase {
    void Initialize(unsigned channel);
    void Destroy();
    void* Delete(const unsigned& flags);
    static void* NFS_THISCALL DeleteEntry(ActionDeviceBase*, unsigned)
        __attribute__((naked, noipa));
    ActionRow* FindRow(int index);
    bool HasChangedValues();
    bool HasNonzeroValues();
    unsigned* AllocateValuesCopy();
    void CopyValuesFrom(const unsigned* const& source);

    union { unsigned vtable; unsigned field_0; };
    sim::InterfaceRegistry registrationStorage;
    unsigned unknown14;
    ActionRow* rows;
    float* previousValues;
    union { float* currentValues; const float* field_20; };
    union { unsigned channel; unsigned field_24; };
    union { float valueScale; unsigned field_28; };
};

static_assert(sizeof(ActionRow) == 0x10);
static_assert(sizeof(ActionDeviceBase) == 0x2c);
static_assert(offsetof(ActionDeviceBase, registrationStorage) == 4);
static_assert(offsetof(ActionDeviceBase, rows) == 0x18);
static_assert(offsetof(ActionDeviceBase, previousValues) == 0x1c);
static_assert(offsetof(ActionDeviceBase, currentValues) == 0x20);
static_assert(offsetof(ActionDeviceBase, channel) == 0x24);
static_assert(offsetof(ActionDeviceBase, valueScale) == 0x28);

}  // namespace nfs::input
