#pragma once

#include <cstddef>

namespace nfs::frontend {

// VOLevelOfDetail, as its methods read it. Offsets are from the bodies at
// 0x0051B870; the size is not known.
struct VOLevelOfDetail {
    unsigned char pad_0[0x2a];
    unsigned char field_2a;
    unsigned char pad_2b[0x59];
    float field_84;
};
static_assert(offsetof(VOLevelOfDetail, field_2a) == 0x2a);
static_assert(offsetof(VOLevelOfDetail, field_84) == 0x84);

}  // namespace nfs::frontend
