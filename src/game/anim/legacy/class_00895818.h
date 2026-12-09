#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x00895818, as its methods read it. Offsets
// are from the body at 0x004A3890; the size is not known (no constructor
// read). The words at +0x18 and +0x24 are read both as byte pointers and as
// untyped pointers and stay At<>.
// Further fields are from the bodies at 0x00495DB0, 0x004968E0.
struct Class_00895818 {
    unsigned char pad_0[0xc];
    void* field_c;
    int field_10;
    void* field_14;
    unsigned char pad_18[0x4];
    int field_1c;
    void* field_20;
    unsigned char pad_24[0x4];
    int field_28;
    unsigned char* field_2c;
};
static_assert(offsetof(Class_00895818, field_c) == 0xc);
static_assert(offsetof(Class_00895818, field_10) == 0x10);
static_assert(offsetof(Class_00895818, field_14) == 0x14);
static_assert(offsetof(Class_00895818, field_1c) == 0x1c);
static_assert(offsetof(Class_00895818, field_20) == 0x20);
static_assert(offsetof(Class_00895818, field_28) == 0x28);
static_assert(offsetof(Class_00895818, field_2c) == 0x2c);

}  // namespace nfs::anim
