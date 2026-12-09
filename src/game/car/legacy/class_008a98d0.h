#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008A98D0 (laid at +0x00 by 0x00670CF0,
// with 0x008A9770 at +0x50), as its own methods read it. Offsets are from
// the body at 0x0066A340; the size is not known (no allocation read).
// The fields +0x0, +0x8, +0x48, +0x50, +0x58, +0x60, +0x64, +0x68 are read
// by the body at 0x00670CF0 (this-flow attribution).
struct Class_008A98D0 {
    // Native scalar deletion takes the flags word by value.
    static void* NFS_THISCALL Delete(void* self, unsigned flags)
        __attribute__((force_align_arg_pointer));

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x3c];
    unsigned field_48;
    unsigned char pad_4c[0x4];
    unsigned field_50;
    unsigned char pad_54[0x4];
    unsigned field_58;
    unsigned char pad_5c[0x4];
    unsigned field_60;
    unsigned field_64;
    unsigned field_68;
    unsigned char pad_6c[0xd8];
    int field_144;
};
static_assert(offsetof(Class_008A98D0, field_0) == 0x0);
static_assert(offsetof(Class_008A98D0, field_8) == 0x8);
static_assert(offsetof(Class_008A98D0, field_48) == 0x48);
static_assert(offsetof(Class_008A98D0, field_50) == 0x50);
static_assert(offsetof(Class_008A98D0, field_58) == 0x58);
static_assert(offsetof(Class_008A98D0, field_60) == 0x60);
static_assert(offsetof(Class_008A98D0, field_64) == 0x64);
static_assert(offsetof(Class_008A98D0, field_68) == 0x68);
static_assert(offsetof(Class_008A98D0, field_144) == 0x144);

}  // namespace nfs::car
