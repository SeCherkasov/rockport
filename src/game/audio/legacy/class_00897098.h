#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00897098, as its methods read it. Offsets
// are from the bodies at 0x004AFD70; the size is not known (no constructor
// read).
// Further offsets (+0xF0, +0xF4, +0xFC) are from the body at 0x004AFE90.
struct Class_00897098 {
    unsigned char pad_0[0x10];
    unsigned field_10;
    float field_14;
    float field_18;
    unsigned char pad_1c[0x4];
    unsigned field_20;
    float field_24;
    float field_28;
    unsigned char pad_2c[0x4];
    unsigned field_30;
    float field_34;
    float field_38;
    unsigned char pad_3c[0x4];
    unsigned field_40;
    unsigned char pad_44[0x3c];
    unsigned field_80;
    unsigned char pad_84[0x1c];
    unsigned field_a0;
    float field_a4;
    float field_a8;
    unsigned char pad_ac[0x28];
    int field_d4;
    unsigned char pad_d8[0x18];
    void* releaseListener;
    int field_f4;
    unsigned char pad_f8[0x4];
    unsigned char field_fc;

    static void* NFS_THISCALL SetReleaseListener(Class_00897098* self, void* listener);
};
static_assert(offsetof(Class_00897098, field_10) == 0x10);
static_assert(offsetof(Class_00897098, field_14) == 0x14);
static_assert(offsetof(Class_00897098, field_18) == 0x18);
static_assert(offsetof(Class_00897098, field_20) == 0x20);
static_assert(offsetof(Class_00897098, field_24) == 0x24);
static_assert(offsetof(Class_00897098, field_28) == 0x28);
static_assert(offsetof(Class_00897098, field_30) == 0x30);
static_assert(offsetof(Class_00897098, field_34) == 0x34);
static_assert(offsetof(Class_00897098, field_38) == 0x38);
static_assert(offsetof(Class_00897098, field_40) == 0x40);
static_assert(offsetof(Class_00897098, field_80) == 0x80);
static_assert(offsetof(Class_00897098, field_a0) == 0xa0);
static_assert(offsetof(Class_00897098, field_a4) == 0xa4);
static_assert(offsetof(Class_00897098, field_a8) == 0xa8);
static_assert(offsetof(Class_00897098, field_d4) == 0xd4);
static_assert(offsetof(Class_00897098, releaseListener) == 0xf0);
static_assert(offsetof(Class_00897098, field_f4) == 0xf4);
static_assert(offsetof(Class_00897098, field_fc) == 0xfc);

}  // namespace nfs::audio
