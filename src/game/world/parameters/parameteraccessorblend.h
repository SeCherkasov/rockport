#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// ParameterAccessorBlend, as its methods read it. Offsets written with two
// types stay At<> in the bodies and are not fields here. The size is not known
// here.
// +0x00, +0x10 and +0x14 are from the constructor 0x0075A6C0 (it plants the
// table 0x008B5170 at +0x00).
struct ParameterAccessorBlend {
    static void NFS_THISCALL DestroyEntry(ParameterAccessorBlend* accessor);

    unsigned field_0;
    unsigned char pad_4[0x8];
    unsigned char* field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    void* field_1c;
    int field_20;
};
static_assert(offsetof(ParameterAccessorBlend, field_0) == 0x0);
static_assert(offsetof(ParameterAccessorBlend, field_c) == 0xc);
static_assert(offsetof(ParameterAccessorBlend, field_10) == 0x10);
static_assert(offsetof(ParameterAccessorBlend, field_14) == 0x14);
static_assert(offsetof(ParameterAccessorBlend, field_18) == 0x18);
static_assert(offsetof(ParameterAccessorBlend, field_1c) == 0x1c);
static_assert(offsetof(ParameterAccessorBlend, field_20) == 0x20);

}  // namespace nfs::world
