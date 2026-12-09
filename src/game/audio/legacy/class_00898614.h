#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00898614, as its methods read it. The
// constructor 0x004D8EC0 stores the table at +0 (at 0x004D8EC4). Offsets are
// from the bodies at 0x004D8EC0, 0x004E6150 (this-flow attribution); the
// size is not known (no allocation site read).
struct Class_00898614 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned char pad_18[0x8];
    unsigned field_20;
    unsigned field_24;
    unsigned char pad_28[0x4];
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned char pad_38[0x4];
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;

    // Destroy both child chains while their callbacks see this class's table.
    static void NFS_THISCALL Destroy(Class_00898614* sound)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(Class_00898614, field_0) == 0x0);
static_assert(offsetof(Class_00898614, field_4) == 0x4);
static_assert(offsetof(Class_00898614, field_8) == 0x8);
static_assert(offsetof(Class_00898614, field_c) == 0xc);
static_assert(offsetof(Class_00898614, field_10) == 0x10);
static_assert(offsetof(Class_00898614, field_14) == 0x14);
static_assert(offsetof(Class_00898614, field_20) == 0x20);
static_assert(offsetof(Class_00898614, field_24) == 0x24);
static_assert(offsetof(Class_00898614, field_2c) == 0x2c);
static_assert(offsetof(Class_00898614, field_30) == 0x30);
static_assert(offsetof(Class_00898614, field_34) == 0x34);
static_assert(offsetof(Class_00898614, field_3c) == 0x3c);
static_assert(offsetof(Class_00898614, field_40) == 0x40);
static_assert(offsetof(Class_00898614, field_44) == 0x44);

}  // namespace nfs::audio
