#pragma once

#include <cstddef>

namespace nfs::math {

// eViewPlatInterface, as its methods read it. Offsets are from the bodies at
// 0x006DA9B0, 0x006BE8F0 and 0x006BE940; the size is not known (no
// constructor read).
struct eViewPlatInterface {
    void* field_0;
    unsigned char pad_4[0x58];
    void* field_5c;
};

static_assert(offsetof(eViewPlatInterface, field_0) == 0x0);
static_assert(offsetof(eViewPlatInterface, field_5c) == 0x5c);

}  // namespace nfs::math
