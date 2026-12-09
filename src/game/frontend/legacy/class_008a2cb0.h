#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2CB0, as its methods read it. Offsets
// are from the body at 0x005B1620; the size is not known (no constructor
// read).
// Further fields are from the bodies at 0x005B1610.
struct Class_008A2CB0 {
    unsigned field_0;
    unsigned field_4;
    void* field_8;
};
static_assert(offsetof(Class_008A2CB0, field_0) == 0x0);
static_assert(offsetof(Class_008A2CB0, field_4) == 0x4);
static_assert(offsetof(Class_008A2CB0, field_8) == 0x8);

}  // namespace nfs::frontend
