#pragma once

#include <cstddef>

namespace nfs::message {

// MSetTrafficSpeed, as its methods read it. Offsets and types are from the
// bodies at 0x00404CF0; the size is not proven, so it is not asserted.
struct MSetTrafficSpeed {
    unsigned char pad_0[0x10];
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
};

static_assert(offsetof(MSetTrafficSpeed, field_10) == 0x10);
static_assert(offsetof(MSetTrafficSpeed, field_14) == 0x14);
static_assert(offsetof(MSetTrafficSpeed, field_18) == 0x18);

}  // namespace nfs::message
