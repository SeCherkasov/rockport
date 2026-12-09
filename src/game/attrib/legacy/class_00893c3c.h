#pragma once

#include <cstddef>

namespace nfs::attrib {

// The class whose vtable is at 0x00893C3C, as its methods read it, from the
// pointer to the table. The table is proven by the bodies: 0x00451750 stores
// the table in [this] (at 0x00451756); 0x004545C0 stores the table in [this]
// (at 0x004545C8). Offsets are from the bodies at 0x00451750, 0x004545C0; the
// size is not known.
struct Class_00893C3C {
    unsigned field_0;
    void* field_4;
};
static_assert(offsetof(Class_00893C3C, field_0) == 0x0);
static_assert(offsetof(Class_00893C3C, field_4) == 0x4);

}  // namespace nfs::attrib
