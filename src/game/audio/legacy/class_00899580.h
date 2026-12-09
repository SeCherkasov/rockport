#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00899580 (constructor 0x004F5CE0, destructor
// 0x004F5D60). CARSFX_SingleGinsuEng and CARSFX_DualGinsuEng keep its slots
// 3-15 and add a slot 16. Offsets are from the bodies at 0x004DC670 and
// 0x004EE3E0; offsets read with two types there or in the heirs stay At<>. The
// size is not known here.
// The fields at +0x0, +0x1C, +0x2C are from the bodies at 0x004EE1C0,
// 0x004F5D60.
struct Class_00899580 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned char field_8;
    unsigned char pad_9[0x7];
    void* field_10;
    void* field_14;
    void* field_18;
    unsigned short field_1c;
    unsigned char pad_1e[0xa];
    void* field_28;
    int field_2c;
    void* field_30;
    unsigned char pad_34[0x4];
    void* field_38;
    float field_3c;
    void* field_40;
    void* field_44;
    void* field_48;
};
static_assert(offsetof(Class_00899580, field_0) == 0x0);
static_assert(offsetof(Class_00899580, field_8) == 0x8);
static_assert(offsetof(Class_00899580, field_10) == 0x10);
static_assert(offsetof(Class_00899580, field_14) == 0x14);
static_assert(offsetof(Class_00899580, field_18) == 0x18);
static_assert(offsetof(Class_00899580, field_1c) == 0x1c);
static_assert(offsetof(Class_00899580, field_28) == 0x28);
static_assert(offsetof(Class_00899580, field_2c) == 0x2c);
static_assert(offsetof(Class_00899580, field_30) == 0x30);
static_assert(offsetof(Class_00899580, field_38) == 0x38);
static_assert(offsetof(Class_00899580, field_3c) == 0x3c);
static_assert(offsetof(Class_00899580, field_40) == 0x40);
static_assert(offsetof(Class_00899580, field_44) == 0x44);
static_assert(offsetof(Class_00899580, field_48) == 0x48);

}  // namespace nfs::audio
