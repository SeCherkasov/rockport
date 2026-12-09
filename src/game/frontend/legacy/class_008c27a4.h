#pragma once

#include <cstddef>

namespace nfs::frontend {

// The object behind the table 0x008C27A4: the copy constructor at
// 0x007F9B8E plants it at +0x00 (0x007F9B98) and clears the six words
// after it; the destructor at 0x007F9BCD plants it again (0x007F9BD3).
// The size is not known.
struct Class_008C27A4 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
};
static_assert(offsetof(Class_008C27A4, field_0) == 0x0);
static_assert(offsetof(Class_008C27A4, field_4) == 0x4);
static_assert(offsetof(Class_008C27A4, field_8) == 0x8);
static_assert(offsetof(Class_008C27A4, field_c) == 0xc);
static_assert(offsetof(Class_008C27A4, field_10) == 0x10);
static_assert(offsetof(Class_008C27A4, field_14) == 0x14);
static_assert(offsetof(Class_008C27A4, field_18) == 0x18);

}  // namespace nfs::frontend
