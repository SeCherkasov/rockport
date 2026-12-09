#pragma once

#include <cstddef>

namespace nfs::frontend {

// EShowResults, as its methods read it. Offsets are from the bodies at
// 0x00642140; the size is not known (no constructor read).
struct EShowResults {
    unsigned field_0;
    int field_4;
    unsigned field_8;
    unsigned char field_c;
};

static_assert(offsetof(EShowResults, field_0) == 0x0);
static_assert(offsetof(EShowResults, field_4) == 0x4);
static_assert(offsetof(EShowResults, field_8) == 0x8);
static_assert(offsetof(EShowResults, field_c) == 0xc);

}  // namespace nfs::frontend
