#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A7204, as its methods read it. Read from
// the original: 0x00646570 stores it at +0x00 (0x0064658F). Offsets are from
// the bodies at 0x00646570; the size is not known.
struct Class_008A7204 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
};
static_assert(offsetof(Class_008A7204, field_0) == 0x0);
static_assert(offsetof(Class_008A7204, field_8) == 0x8);
static_assert(offsetof(Class_008A7204, field_c) == 0xc);
static_assert(offsetof(Class_008A7204, field_10) == 0x10);
static_assert(offsetof(Class_008A7204, field_14) == 0x14);
static_assert(offsetof(Class_008A7204, field_18) == 0x18);

}  // namespace nfs::init
