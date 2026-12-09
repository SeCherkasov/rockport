#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2C30, as its methods read it. The
// table: the constructor 0x005AF210 stores it at +0x0 (0x005AF22D),
// 0x005BA240 stores it at +0x0 (0x005BA27B). Offsets are from the bodies at
// 0x005AF210, 0x005BA240; the size is not known.
struct Class_008A2C30 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned char pad_c[0x4];
    unsigned field_10;
};
static_assert(offsetof(Class_008A2C30, field_0) == 0x0);
static_assert(offsetof(Class_008A2C30, field_4) == 0x4);
static_assert(offsetof(Class_008A2C30, field_8) == 0x8);
static_assert(offsetof(Class_008A2C30, field_10) == 0x10);

}  // namespace nfs::frontend
