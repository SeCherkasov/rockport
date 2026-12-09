#pragma once

#include <cstddef>

namespace nfs::ai {

// The class whose vtable is at 0x00891100 (0x00418000 stores it at +0x0).
// Offsets are from the body at 0x00418000; the size is not known (no
// allocation site read).
struct Class_00891100 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    void* field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned char field_2c;
};

static_assert(offsetof(Class_00891100, field_0) == 0x0);
static_assert(offsetof(Class_00891100, field_c) == 0xc);
static_assert(offsetof(Class_00891100, field_10) == 0x10);
static_assert(offsetof(Class_00891100, field_14) == 0x14);
static_assert(offsetof(Class_00891100, field_18) == 0x18);
static_assert(offsetof(Class_00891100, field_1c) == 0x1c);
static_assert(offsetof(Class_00891100, field_20) == 0x20);
static_assert(offsetof(Class_00891100, field_24) == 0x24);
static_assert(offsetof(Class_00891100, field_28) == 0x28);
static_assert(offsetof(Class_00891100, field_2c) == 0x2c);

}  // namespace nfs::ai
