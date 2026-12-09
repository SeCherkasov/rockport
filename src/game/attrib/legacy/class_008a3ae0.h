#pragma once

#include <cstddef>

namespace nfs::attrib {

// The class whose vtable is at 0x008A3AE0, as its methods read it. The
// table: the constructor 0x005F7C10 stores it at +0x0 (0x005F7C31),
// 0x005F9BA0 stores it at +0x0 (0x005F9BD5). Offsets are from the bodies at
// 0x005E2D70, 0x005F6BA0, 0x005F9270, 0x005F9480; the size is not known.
struct Class_008A3AE0 {
    unsigned char pad_0[0x4];
    unsigned char field_4;
    unsigned char pad_5[0x7];
    void* field_c;
    unsigned char pad_10[0x18];
    void* field_28;
    unsigned char pad_2c[0x8];
    void* field_34;
    void* field_38;
    unsigned char field_3c;
    unsigned char field_3d;
};
static_assert(offsetof(Class_008A3AE0, field_4) == 0x4);
static_assert(offsetof(Class_008A3AE0, field_c) == 0xc);
static_assert(offsetof(Class_008A3AE0, field_28) == 0x28);
static_assert(offsetof(Class_008A3AE0, field_34) == 0x34);
static_assert(offsetof(Class_008A3AE0, field_38) == 0x38);
static_assert(offsetof(Class_008A3AE0, field_3c) == 0x3c);
static_assert(offsetof(Class_008A3AE0, field_3d) == 0x3d);

}  // namespace nfs::attrib
