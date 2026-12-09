#pragma once

#include <cstddef>

namespace nfs::frontend {

// Class_008A16D0: the object whose table at +0 is 0x008A16D0; 0x0058E040
// stores it at +0 (0x0058E085). Offsets are from the bodies at 0x0058E040.
// The size is not known (no allocation read). A field is declared only where
// every body reads it as one type; the rest stay At<>.
struct Class_008A16D0 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char field_29;
    unsigned char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    void* field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
};
static_assert(offsetof(Class_008A16D0, field_0) == 0x0);
static_assert(offsetof(Class_008A16D0, field_c) == 0xc);
static_assert(offsetof(Class_008A16D0, field_10) == 0x10);
static_assert(offsetof(Class_008A16D0, field_14) == 0x14);
static_assert(offsetof(Class_008A16D0, field_18) == 0x18);
static_assert(offsetof(Class_008A16D0, field_1c) == 0x1c);
static_assert(offsetof(Class_008A16D0, field_20) == 0x20);
static_assert(offsetof(Class_008A16D0, field_24) == 0x24);
static_assert(offsetof(Class_008A16D0, field_28) == 0x28);
static_assert(offsetof(Class_008A16D0, field_29) == 0x29);
static_assert(offsetof(Class_008A16D0, field_2a) == 0x2a);
static_assert(offsetof(Class_008A16D0, field_2c) == 0x2c);
static_assert(offsetof(Class_008A16D0, field_30) == 0x30);
static_assert(offsetof(Class_008A16D0, field_34) == 0x34);
static_assert(offsetof(Class_008A16D0, field_38) == 0x38);
static_assert(offsetof(Class_008A16D0, field_3c) == 0x3c);
static_assert(offsetof(Class_008A16D0, field_40) == 0x40);
static_assert(offsetof(Class_008A16D0, field_44) == 0x44);
static_assert(offsetof(Class_008A16D0, field_48) == 0x48);

}  // namespace nfs::frontend
