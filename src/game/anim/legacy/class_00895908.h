#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x00895908, as its methods read it. Offsets
// are from the bodies at 0x00497B90, 0x00498420; the size is not known (no
// constructor read).
struct Class_00895908 {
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
static_assert(offsetof(Class_00895908, field_c) == 0xc);
static_assert(offsetof(Class_00895908, field_10) == 0x10);
static_assert(offsetof(Class_00895908, field_14) == 0x14);
static_assert(offsetof(Class_00895908, field_18) == 0x18);
static_assert(offsetof(Class_00895908, field_1c) == 0x1c);
static_assert(offsetof(Class_00895908, field_24) == 0x24);
static_assert(offsetof(Class_00895908, field_28) == 0x28);
static_assert(offsetof(Class_00895908, field_2c) == 0x2c);

}  // namespace nfs::anim
