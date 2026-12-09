#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x00895868 (stored at +0x0 by 0x00496B00, 0x00496B40), as
// its methods read it. Offsets are from the bodies at 0x004A42C0, 0x004A4C70; the size is not known
// (no allocation site read).
struct Class_00895868 {
    unsigned char pad_0[0xc];
    void* field_c;
    unsigned char* field_10;
    unsigned char* field_14;
    int field_18;
    int field_1c;
    unsigned char pad_20[0x4];
    unsigned char* field_24;
    unsigned char* field_28;
    unsigned char* field_2c;
};

static_assert(offsetof(Class_00895868, field_c) == 0xc);
static_assert(offsetof(Class_00895868, field_10) == 0x10);
static_assert(offsetof(Class_00895868, field_14) == 0x14);
static_assert(offsetof(Class_00895868, field_18) == 0x18);
static_assert(offsetof(Class_00895868, field_1c) == 0x1c);
static_assert(offsetof(Class_00895868, field_24) == 0x24);
static_assert(offsetof(Class_00895868, field_28) == 0x28);
static_assert(offsetof(Class_00895868, field_2c) == 0x2c);

}  // namespace nfs::anim
