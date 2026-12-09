#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::attrib {

struct CollectionHandle;

// DebugVehicleSelection, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct DebugVehicleSelection {
    unsigned char pad_0[0x18];
    unsigned field_18;
    unsigned char pad_1c[0x8];
    int field_24;

    static unsigned NFS_THISCALL SelectionSlot08(DebugVehicleSelection*, unsigned, unsigned);

    // Append eligible class collections; the existing list is not cleared.
    static void NFS_THISCALL InitializeSelectionList(DebugVehicleSelection* self)
        __attribute__((force_align_arg_pointer));

private:
    static void ReserveForClass(void* into, void* described);
    static void AppendEligibleVehicle(void* into, CollectionHandle& handle);
};
static_assert(offsetof(DebugVehicleSelection, field_18) == 0x18);
static_assert(offsetof(DebugVehicleSelection, field_24) == 0x24);

}  // namespace nfs::attrib
