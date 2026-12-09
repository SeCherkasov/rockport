#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x00895C00, as its methods read it. Offsets
// are from the bodies at 0x004AA420 and 0x004AA580; +0x18 is read both as a
// float and as a word and stays At<> in the bodies. The size is not known
// (no constructor read).
// The fields at +0x48, +0x58 are from the body at 0x004A9AF0.
struct Class_00895C00 {
    unsigned char pad_0[0x10];
    void* field_10;
    void* field_14;
    unsigned char pad_18[0xc];
    void* field_24;
    float field_28;
    float field_2c;
    float field_30;
    float field_34;
    float field_38;
    unsigned field_3c;
    float field_40;
    unsigned char pad_44[0x4];
    unsigned field_48;
    unsigned char pad_4c[0xc];
    unsigned char field_58;
};

static_assert(offsetof(Class_00895C00, field_10) == 0x10);
static_assert(offsetof(Class_00895C00, field_14) == 0x14);
static_assert(offsetof(Class_00895C00, field_24) == 0x24);
static_assert(offsetof(Class_00895C00, field_28) == 0x28);
static_assert(offsetof(Class_00895C00, field_2c) == 0x2c);
static_assert(offsetof(Class_00895C00, field_30) == 0x30);
static_assert(offsetof(Class_00895C00, field_34) == 0x34);
static_assert(offsetof(Class_00895C00, field_38) == 0x38);
static_assert(offsetof(Class_00895C00, field_3c) == 0x3c);
static_assert(offsetof(Class_00895C00, field_40) == 0x40);
static_assert(offsetof(Class_00895C00, field_48) == 0x48);
static_assert(offsetof(Class_00895C00, field_58) == 0x58);

}  // namespace nfs::anim
