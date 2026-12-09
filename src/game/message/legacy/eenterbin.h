#pragma once

#include <cstddef>

namespace nfs::message {

// EEnterBin, as its methods read it. Offsets are from the bodies at
// 0x0062C2D0; the size is not known.
struct EEnterBin {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
};
static_assert(offsetof(EEnterBin, field_0) == 0x0);
static_assert(offsetof(EEnterBin, field_4) == 0x4);
static_assert(offsetof(EEnterBin, field_8) == 0x8);

}  // namespace nfs::message
