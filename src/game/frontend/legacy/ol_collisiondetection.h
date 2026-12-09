#pragma once

#include <cstddef>

namespace nfs::frontend {

// OL_CollisionDetection, as its methods read it. Offsets are from the
// bodies at 0x007ABC40; the size is not known (no constructor read).
struct OL_CollisionDetection {
    unsigned char pad_0[0x2a];
    unsigned char field_2a;
};
static_assert(offsetof(OL_CollisionDetection, field_2a) == 0x2a);

}  // namespace nfs::frontend
