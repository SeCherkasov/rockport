#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A1450. Offsets are from the bodies at
// 0x00574680; the size is not known (no allocation site read).
// The field at +0x0 is from the body at 0x00589470.
struct Class_008A1450 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    float field_c;
    float field_10;
    unsigned char pad_14[0x8];
    float field_1c;
    float field_20;
    void* field_24;
    unsigned char pad_28[0x4];
    void* field_2c;
    void* field_30;
    unsigned char pad_34[0x8];
    float field_3c;
    unsigned char pad_40[0x4];
    float field_44;
    float field_48;
    void* field_4c;
    void* field_50;
    unsigned char pad_54[0x8];
    void* field_5c;
};
static_assert(offsetof(Class_008A1450, field_0) == 0x0);
static_assert(offsetof(Class_008A1450, field_c) == 0xc);
static_assert(offsetof(Class_008A1450, field_10) == 0x10);
static_assert(offsetof(Class_008A1450, field_1c) == 0x1c);
static_assert(offsetof(Class_008A1450, field_20) == 0x20);
static_assert(offsetof(Class_008A1450, field_24) == 0x24);
static_assert(offsetof(Class_008A1450, field_2c) == 0x2c);
static_assert(offsetof(Class_008A1450, field_30) == 0x30);
static_assert(offsetof(Class_008A1450, field_3c) == 0x3c);
static_assert(offsetof(Class_008A1450, field_44) == 0x44);
static_assert(offsetof(Class_008A1450, field_48) == 0x48);
static_assert(offsetof(Class_008A1450, field_4c) == 0x4c);
static_assert(offsetof(Class_008A1450, field_50) == 0x50);
static_assert(offsetof(Class_008A1450, field_5c) == 0x5c);

}  // namespace nfs::frontend
