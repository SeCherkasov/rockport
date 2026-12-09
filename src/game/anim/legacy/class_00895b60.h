#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x00895B60, as its methods read it. Read from
// the original: 0x004A6D10 is slot 6 of the table; 0x004A6D10 calls 0x0049AF00
// on the same object (`mov ecx,ebx` before 0x004A74BA); 0x0049AED0 is slot 15
// of the table. Offsets are from the bodies at 0x0049AF00, 0x004A6D10; the size
// is not known.
struct Class_00895B60 {
    unsigned char pad_0[0x10];
    unsigned short field_10;
    unsigned char field_12;
    unsigned char field_13;
    const unsigned* field_14;
};
static_assert(offsetof(Class_00895B60, field_10) == 0x10);
static_assert(offsetof(Class_00895B60, field_12) == 0x12);
static_assert(offsetof(Class_00895B60, field_13) == 0x13);
static_assert(offsetof(Class_00895B60, field_14) == 0x14);

}  // namespace nfs::anim
