#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089C360. Offsets are from the bodies at
// 0x00511AE0, 0x0051F7B0, 0x0051F8A0, 0x0051F9D0, 0x00530570, 0x00552C50;
// the size is not known (no allocation site read).
struct Class_0089C360 {
    unsigned char pad_0[0xc];
    float field_c;
    float field_10;
    unsigned char pad_14[0x10];
    void* field_24;
    unsigned char pad_28[0x4];
    void* field_2c;
    unsigned char pad_30[0x8];
    unsigned field_38;
    unsigned field_3c;
    void* field_40;
    void* field_44;
    unsigned char field_48;
    unsigned char field_49;
};
static_assert(offsetof(Class_0089C360, field_c) == 0xc);
static_assert(offsetof(Class_0089C360, field_10) == 0x10);
static_assert(offsetof(Class_0089C360, field_24) == 0x24);
static_assert(offsetof(Class_0089C360, field_2c) == 0x2c);
static_assert(offsetof(Class_0089C360, field_38) == 0x38);
static_assert(offsetof(Class_0089C360, field_3c) == 0x3c);
static_assert(offsetof(Class_0089C360, field_40) == 0x40);
static_assert(offsetof(Class_0089C360, field_44) == 0x44);
static_assert(offsetof(Class_0089C360, field_48) == 0x48);
static_assert(offsetof(Class_0089C360, field_49) == 0x49);

}  // namespace nfs::frontend
