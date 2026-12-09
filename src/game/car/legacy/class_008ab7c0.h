#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AB7C0, as its methods read it. Read from
// the original: 0x006A1560 is slot 6 of the table; 0x006A1370 is slot 15 of the
// table; 0x006A11B0 is slot 9 of the table; 0x006A1340 is slot 3 of the table;
// 0x006A1350 is slot 2 of the table; 0x006A1360 is slot 4 of the table. Offsets
// are from the bodies at 0x006A11B0, 0x006A1340, 0x006A1350, 0x006A1360,
// 0x006A1370, 0x006A1560; the size is not known.
struct Class_008AB7C0 {
    unsigned char pad_0[0x14];
    unsigned field_14;
    unsigned char pad_18[0x4];
    unsigned field_1c;
    float field_20;
    unsigned char pad_24[0x50];
    float field_74;
    unsigned char pad_78[0x14];
    void* field_8c;
    unsigned char pad_90[0x4c];
    void* field_dc;
    unsigned char pad_e0[0x8];
    float field_e8;
};
static_assert(offsetof(Class_008AB7C0, field_14) == 0x14);
static_assert(offsetof(Class_008AB7C0, field_1c) == 0x1c);
static_assert(offsetof(Class_008AB7C0, field_20) == 0x20);
static_assert(offsetof(Class_008AB7C0, field_74) == 0x74);
static_assert(offsetof(Class_008AB7C0, field_8c) == 0x8c);
static_assert(offsetof(Class_008AB7C0, field_dc) == 0xdc);
static_assert(offsetof(Class_008AB7C0, field_e8) == 0xe8);

}  // namespace nfs::car
