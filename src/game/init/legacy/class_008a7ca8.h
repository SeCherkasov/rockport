#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A7CA8, as its methods read it. Read from
// the original: 0x0063B660 stores it at +0x00 (0x0063B6D9); 0x0063B790 stores
// it at +0x00 (0x0063B7B5). Offsets are from the bodies at 0x0063B660,
// 0x0063B790; the size is not known.
struct Class_008A7CA8 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[0x7];
    unsigned field_30;
};
static_assert(offsetof(Class_008A7CA8, field_0) == 0x0);
static_assert(offsetof(Class_008A7CA8, field_4) == 0x4);
static_assert(offsetof(Class_008A7CA8, field_8) == 0x8);
static_assert(offsetof(Class_008A7CA8, field_c) == 0xc);
static_assert(offsetof(Class_008A7CA8, field_10) == 0x10);
static_assert(offsetof(Class_008A7CA8, field_14) == 0x14);
static_assert(offsetof(Class_008A7CA8, field_18) == 0x18);
static_assert(offsetof(Class_008A7CA8, field_1c) == 0x1c);
static_assert(offsetof(Class_008A7CA8, field_20) == 0x20);
static_assert(offsetof(Class_008A7CA8, field_24) == 0x24);
static_assert(offsetof(Class_008A7CA8, field_28) == 0x28);
static_assert(offsetof(Class_008A7CA8, field_30) == 0x30);

}  // namespace nfs::init
