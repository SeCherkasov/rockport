#pragma once

#include <cstddef>

namespace nfs::lua {

// The class whose vtable is at 0x008B0B00 (0x006F9EA0 stores it at +0x0).
// Offsets are from the body at 0x006F9EA0; the size is not known (no
// allocation site read).
struct Class_008B0B00 {
    unsigned field_0;
    unsigned char pad_4[0x20];
    unsigned field_24;
    unsigned char pad_28[0x4];
    unsigned field_2c;
    unsigned char pad_30[0x8];
    unsigned field_38;
    unsigned char pad_3c[0xc];
    void* field_48;
};

static_assert(offsetof(Class_008B0B00, field_0) == 0x0);
static_assert(offsetof(Class_008B0B00, field_24) == 0x24);
static_assert(offsetof(Class_008B0B00, field_2c) == 0x2c);
static_assert(offsetof(Class_008B0B00, field_38) == 0x38);
static_assert(offsetof(Class_008B0B00, field_48) == 0x48);

}  // namespace nfs::lua
