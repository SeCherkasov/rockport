#pragma once

#include <cstddef>

namespace nfs::frontend {

// Timer, as its methods read it. Offsets
// written with two types stay At<> in the bodies and are not fields here.
// The size is not known here.
struct Timer {
    int field_0;
};

static_assert(offsetof(Timer, field_0) == 0x0);

}  // namespace nfs::frontend
