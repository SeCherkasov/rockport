#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A071C (its destructor 0x0057F4B0 stores
// that table; the constructors 0x0056ED70 and 0x0056EF10 of the tables that
// follow it store the byte at +0x04 the same way). Offsets are from the
// bodies at 0x00580E60, 0x00590680, 0x0056ED70, 0x0056EF10; the size is not
// known (no allocation site read).
struct Class_008A071C {
    unsigned char pad_0[0x4];
    unsigned char field_4;
};
static_assert(offsetof(Class_008A071C, field_4) == 0x4);

}  // namespace nfs::frontend
