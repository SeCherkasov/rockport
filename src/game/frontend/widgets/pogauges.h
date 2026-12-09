#pragma once

#include <cstddef>

namespace nfs::frontend {

// POGauges, as its methods read it. Offsets and types are from the bodies
// at 0x0051CA30; the size is not proven, so it is not asserted.
struct POGauges {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
};

static_assert(offsetof(POGauges, field_2c) == 0x2c);
static_assert(offsetof(POGauges, field_30) == 0x30);

}  // namespace nfs::frontend
