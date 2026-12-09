#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089DD2C.
// It is written at +0 by 0x00537890 (at 0x005378A0).
// Offsets are from the body at 0x00537890;
// the size is not known.
struct Class_0089DD2C {
    unsigned field_0;
    unsigned char pad_4[0x8];
    void* field_c;
    unsigned char pad_10[0x4];
    unsigned char field_14;
    unsigned char pad_15[0x3];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char field_29;
    unsigned char field_2a;
    unsigned char pad_2b[0x11];
    unsigned field_3c;
    unsigned char field_40;
};

static_assert(offsetof(Class_0089DD2C, field_0) == 0x0);
static_assert(offsetof(Class_0089DD2C, field_c) == 0xc);
static_assert(offsetof(Class_0089DD2C, field_14) == 0x14);
static_assert(offsetof(Class_0089DD2C, field_18) == 0x18);
static_assert(offsetof(Class_0089DD2C, field_1c) == 0x1c);
static_assert(offsetof(Class_0089DD2C, field_20) == 0x20);
static_assert(offsetof(Class_0089DD2C, field_24) == 0x24);
static_assert(offsetof(Class_0089DD2C, field_28) == 0x28);
static_assert(offsetof(Class_0089DD2C, field_29) == 0x29);
static_assert(offsetof(Class_0089DD2C, field_2a) == 0x2a);
static_assert(offsetof(Class_0089DD2C, field_3c) == 0x3c);
static_assert(offsetof(Class_0089DD2C, field_40) == 0x40);

}  // namespace nfs::frontend
