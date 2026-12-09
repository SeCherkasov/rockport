#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A68CC.
// It is written at +0 by 0x00620DF0 (at 0x00620E12).
// Offsets are from the body at 0x00620DF0;
// the size is not known.
struct Class_008A68CC {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
};

static_assert(offsetof(Class_008A68CC, field_0) == 0x0);
static_assert(offsetof(Class_008A68CC, field_8) == 0x8);
static_assert(offsetof(Class_008A68CC, field_c) == 0xc);
static_assert(offsetof(Class_008A68CC, field_10) == 0x10);
static_assert(offsetof(Class_008A68CC, field_14) == 0x14);
static_assert(offsetof(Class_008A68CC, field_18) == 0x18);

}  // namespace nfs::init
