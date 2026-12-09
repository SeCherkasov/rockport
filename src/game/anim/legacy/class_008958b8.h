#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x008958B8 (stored at +0x0 by 0x00497080, 0x004970C0), as
// its methods read it. Offsets are from the body at 0x004A9550; the size is not known
// (no allocation site read).
// The fields at +0x0, +0x4, +0x8 are from the bodies at 0x00497080,
// 0x004970C0.
struct Class_008958B8 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    void* field_c;
    unsigned char pad_10[0x4];
    unsigned char* field_14;
    int field_18;
    int field_1c;
    unsigned char pad_20[0x8];
    int field_28;
    unsigned char pad_2c[0x8];
    unsigned char* field_34;
    unsigned char* field_38;
    void* field_3c;
};

static_assert(offsetof(Class_008958B8, field_0) == 0x0);
static_assert(offsetof(Class_008958B8, field_4) == 0x4);
static_assert(offsetof(Class_008958B8, field_8) == 0x8);
static_assert(offsetof(Class_008958B8, field_c) == 0xc);
static_assert(offsetof(Class_008958B8, field_14) == 0x14);
static_assert(offsetof(Class_008958B8, field_18) == 0x18);
static_assert(offsetof(Class_008958B8, field_1c) == 0x1c);
static_assert(offsetof(Class_008958B8, field_28) == 0x28);
static_assert(offsetof(Class_008958B8, field_34) == 0x34);
static_assert(offsetof(Class_008958B8, field_38) == 0x38);
static_assert(offsetof(Class_008958B8, field_3c) == 0x3c);

}  // namespace nfs::anim
