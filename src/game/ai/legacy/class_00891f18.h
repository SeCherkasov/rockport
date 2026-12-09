#pragma once

#include <cstddef>

namespace nfs::ai {

// The class whose vtable is at 0x00891F18.
// The table holds 0x00432550, 0x00432570.
// Offsets are from the body at 0x00432550;
// the size is not known.
struct Class_00891F18 {
    unsigned char pad_0[0x14];
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
};

static_assert(offsetof(Class_00891F18, field_14) == 0x14);
static_assert(offsetof(Class_00891F18, field_18) == 0x18);
static_assert(offsetof(Class_00891F18, field_1c) == 0x1c);

}  // namespace nfs::ai
