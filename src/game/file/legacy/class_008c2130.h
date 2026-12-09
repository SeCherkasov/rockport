#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2130, as its methods read it. Offsets are
// from the bodies at 0x007EFF2F (stores the table at +0x00); the size is not
// known (no allocation site read).
struct Class_008C2130 {
    unsigned field_0;
};

static_assert(offsetof(Class_008C2130, field_0) == 0x0);

}  // namespace nfs::file
