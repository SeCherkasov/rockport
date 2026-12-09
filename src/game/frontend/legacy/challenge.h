#pragma once

#include <cstddef>

namespace nfs::frontend {

// Challenge, as its methods read it. Offsets are from the bodies at
// 0x005289D0; the size is not known (no constructor read).
struct Challenge {
    unsigned char pad_0[0x45];
    char field_45;
};

static_assert(offsetof(Challenge, field_45) == 0x45);

}  // namespace nfs::frontend
