#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B8054 (its constructor 0x007C2990
// stores that table), as its methods read it. Offsets are from the bodies at
// 0x007BB870, 0x007B1070, 0x007C0530, 0x007C0980, 0x007BFFF0 (slots 1, 3, 6,
// 9, 17); the size is not known (no allocation site read). Words read under
// two types stay At<> in the bodies and are not fields here: +0x148 and
// +0x150 (a state, compared as int and as unsigned), +0x1A8 and +0x1AC (a
// pointer in 0x007BB870, an int in 0x007B1070), +0x1BC (an index, int in
// 0x007C0980 and unsigned in 0x007C0530).
// Further offsets (+0x110, +0x119, +0x11A, +0x11C, +0x129) are from the body
// at 0x0050E7F0.
struct Class_008B8054 {
    unsigned char pad_0[0x10];
    void* field_10;
    unsigned char pad_14[0x24];
    void* field_38;
    unsigned char pad_3c[0x1b];
    unsigned char field_57;
    unsigned char pad_58[0xb8];
    unsigned field_110;
    unsigned char pad_114[0x5];
    unsigned char field_119;
    unsigned char field_11a;
    unsigned char field_11b;
    unsigned char field_11c;
    unsigned char pad_11d[0xc];
    unsigned char field_129;
    unsigned char pad_12a[0x22];
    unsigned field_14c;
    unsigned char pad_150[0x4];
    unsigned field_154;
    unsigned char pad_158[0x4];
    unsigned field_15c;
    unsigned char pad_160[0x50];
    int field_1b0;
    unsigned char pad_1b4[0xc];
    int field_1c0;
    int field_1c4;
    int field_1c8;
    unsigned char pad_1cc[0x6c];
    void* field_238;
    unsigned char pad_23c[0x98];
    void* field_2d4;
    void* field_2d8;
    void* field_2dc;
    int field_2e0;
};
static_assert(offsetof(Class_008B8054, field_10) == 0x10);
static_assert(offsetof(Class_008B8054, field_38) == 0x38);
static_assert(offsetof(Class_008B8054, field_57) == 0x57);
static_assert(offsetof(Class_008B8054, field_110) == 0x110);
static_assert(offsetof(Class_008B8054, field_119) == 0x119);
static_assert(offsetof(Class_008B8054, field_11a) == 0x11a);
static_assert(offsetof(Class_008B8054, field_11b) == 0x11b);
static_assert(offsetof(Class_008B8054, field_11c) == 0x11c);
static_assert(offsetof(Class_008B8054, field_129) == 0x129);
static_assert(offsetof(Class_008B8054, field_14c) == 0x14c);
static_assert(offsetof(Class_008B8054, field_154) == 0x154);
static_assert(offsetof(Class_008B8054, field_15c) == 0x15c);
static_assert(offsetof(Class_008B8054, field_1b0) == 0x1b0);
static_assert(offsetof(Class_008B8054, field_1c0) == 0x1c0);
static_assert(offsetof(Class_008B8054, field_1c4) == 0x1c4);
static_assert(offsetof(Class_008B8054, field_1c8) == 0x1c8);
static_assert(offsetof(Class_008B8054, field_238) == 0x238);
static_assert(offsetof(Class_008B8054, field_2d4) == 0x2d4);
static_assert(offsetof(Class_008B8054, field_2d8) == 0x2d8);
static_assert(offsetof(Class_008B8054, field_2dc) == 0x2dc);
static_assert(offsetof(Class_008B8054, field_2e0) == 0x2e0);

}  // namespace nfs::frontend
