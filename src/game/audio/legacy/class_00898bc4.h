#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00898BC4, as its methods read it, from the
// pointer to the table. The table is proven by the bodies: 0x004E3EB0 stores
// the table in [this] (at 0x004E3EB4). Offsets are from the body at
// 0x004E3EB0; the size is not known.
struct Class_00898BC4 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned char pad_20[0xc];
    unsigned field_2c;
    unsigned char pad_30[0x4];
    unsigned char field_34;
    unsigned char pad_35[0x3];
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    unsigned field_58;
    unsigned field_5c;
    unsigned field_60;
    unsigned field_64;
    unsigned field_68;
};
static_assert(offsetof(Class_00898BC4, field_0) == 0x0);
static_assert(offsetof(Class_00898BC4, field_8) == 0x8);
static_assert(offsetof(Class_00898BC4, field_c) == 0xc);
static_assert(offsetof(Class_00898BC4, field_10) == 0x10);
static_assert(offsetof(Class_00898BC4, field_14) == 0x14);
static_assert(offsetof(Class_00898BC4, field_18) == 0x18);
static_assert(offsetof(Class_00898BC4, field_1c) == 0x1c);
static_assert(offsetof(Class_00898BC4, field_2c) == 0x2c);
static_assert(offsetof(Class_00898BC4, field_34) == 0x34);
static_assert(offsetof(Class_00898BC4, field_38) == 0x38);
static_assert(offsetof(Class_00898BC4, field_3c) == 0x3c);
static_assert(offsetof(Class_00898BC4, field_40) == 0x40);
static_assert(offsetof(Class_00898BC4, field_44) == 0x44);
static_assert(offsetof(Class_00898BC4, field_48) == 0x48);
static_assert(offsetof(Class_00898BC4, field_4c) == 0x4c);
static_assert(offsetof(Class_00898BC4, field_50) == 0x50);
static_assert(offsetof(Class_00898BC4, field_54) == 0x54);
static_assert(offsetof(Class_00898BC4, field_58) == 0x58);
static_assert(offsetof(Class_00898BC4, field_5c) == 0x5c);
static_assert(offsetof(Class_00898BC4, field_60) == 0x60);
static_assert(offsetof(Class_00898BC4, field_64) == 0x64);
static_assert(offsetof(Class_00898BC4, field_68) == 0x68);

}  // namespace nfs::audio
