#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x008B24F0, as its methods read it. It derives
// from the class whose vtable is at 0x008B1D20. Offsets are from the bodies
// at 0x00712CD0 and 0x0071DFF0; the size is not known (no constructor read).
// +0x28 (a byte and a word), +0x2C (read as two pointer types), +0x3C (a
// string in the base, a pointer here), +0x74/+0x78 (sub-objects taken by
// address) and +0x80 (two pointer types) stay with the bodies.
// +0x0, +0x10, +0x20, +0x24, +0x98, +0xA0 are from the bodies at
// 0x006FF8E0, 0x006FF9E0, 0x0070F330.
struct Class_008B24F0 {
    unsigned field_0;
    unsigned char field_4;
    unsigned char pad_5[0xb];
    void* field_10;
    unsigned char pad_14[0xc];
    void* field_20;
    void* field_24;
    unsigned char pad_28[0x8];
    void* field_30;
    void* field_34;
    void* field_38;
    unsigned char pad_3c[0x4];
    unsigned field_40;
    void* field_44;
    unsigned char pad_48[0x34];
    void** field_7c;
    unsigned char pad_80[0x8];
    void* field_88;
    unsigned field_8c;
    unsigned field_90;
    short field_94;
    unsigned char pad_96[0x2];
    void* field_98;
    unsigned char pad_9c[0x4];
    int field_a0;
};
static_assert(offsetof(Class_008B24F0, field_0) == 0x0);
static_assert(offsetof(Class_008B24F0, field_4) == 0x4);
static_assert(offsetof(Class_008B24F0, field_10) == 0x10);
static_assert(offsetof(Class_008B24F0, field_20) == 0x20);
static_assert(offsetof(Class_008B24F0, field_24) == 0x24);
static_assert(offsetof(Class_008B24F0, field_30) == 0x30);
static_assert(offsetof(Class_008B24F0, field_34) == 0x34);
static_assert(offsetof(Class_008B24F0, field_38) == 0x38);
static_assert(offsetof(Class_008B24F0, field_40) == 0x40);
static_assert(offsetof(Class_008B24F0, field_44) == 0x44);
static_assert(offsetof(Class_008B24F0, field_7c) == 0x7c);
static_assert(offsetof(Class_008B24F0, field_88) == 0x88);
static_assert(offsetof(Class_008B24F0, field_8c) == 0x8c);
static_assert(offsetof(Class_008B24F0, field_90) == 0x90);
static_assert(offsetof(Class_008B24F0, field_94) == 0x94);
static_assert(offsetof(Class_008B24F0, field_98) == 0x98);
static_assert(offsetof(Class_008B24F0, field_a0) == 0xa0);

}  // namespace nfs::audio
