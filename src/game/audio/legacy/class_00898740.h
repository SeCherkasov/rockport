#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00898740, as its methods read it. Offsets
// are from the bodies at 0x004E6530, 0x004F3350; the size is not known (no
// constructor read).
// Further offsets are from the bodies at 0x004D9E30.
struct Class_00898740 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    void* field_10;
    unsigned field_14;
    unsigned char field_18;
    unsigned char pad_19[0x3];
    unsigned field_1c;
    unsigned field_20;
    int field_24;
};
static_assert(offsetof(Class_00898740, field_10) == 0x10);
static_assert(offsetof(Class_00898740, field_18) == 0x18);
static_assert(offsetof(Class_00898740, field_24) == 0x24);
static_assert(offsetof(Class_00898740, field_0) == 0x0);
static_assert(offsetof(Class_00898740, field_4) == 0x4);
static_assert(offsetof(Class_00898740, field_8) == 0x8);
static_assert(offsetof(Class_00898740, field_c) == 0xc);
static_assert(offsetof(Class_00898740, field_14) == 0x14);
static_assert(offsetof(Class_00898740, field_1c) == 0x1c);
static_assert(offsetof(Class_00898740, field_20) == 0x20);

}  // namespace nfs::audio
