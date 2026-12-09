#pragma once

#include <cstddef>

namespace nfs::frontend {

// CustomizationScreenHelper, as its methods read it. Offsets are from the
// bodies at 0x007A69B0, 0x007A69F0; the size is not known (no constructor
// read).
// The fields +0x4 are read by the body at 0x007A69B0 (this-flow
// attribution).
struct CustomizationScreenHelper {
    unsigned char pad_0[0x4];
    const char* field_4;
    unsigned char pad_8[0x4];
    unsigned char field_c;
};

static_assert(offsetof(CustomizationScreenHelper, field_4) == 0x4);
static_assert(offsetof(CustomizationScreenHelper, field_c) == 0xc);

}  // namespace nfs::frontend
