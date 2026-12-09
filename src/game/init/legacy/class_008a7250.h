#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A7250, as its methods read it, from the
// pointer to the table. The table is proven by the bodies: 0x00624300 stores
// the table in [this] (at 0x0062431D). Offsets are from the body at
// 0x00624300; the size is not known.
struct Class_008A7250 {
    unsigned field_0;
};
static_assert(offsetof(Class_008A7250, field_0) == 0x0);

}  // namespace nfs::init
