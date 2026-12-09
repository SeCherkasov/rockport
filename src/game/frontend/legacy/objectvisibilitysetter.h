#pragma once

#include <cstddef>

namespace nfs::frontend {

// ObjectVisibilitySetter, as its methods read it. Offsets are from the
// bodies at 0x005254B0; `this` is the object itself in each. The size is not
// known.
struct ObjectVisibilitySetter {
    unsigned char pad_0[0x4];
    unsigned char field_4;
};
static_assert(offsetof(ObjectVisibilitySetter, field_4) == 0x4);

}  // namespace nfs::frontend
