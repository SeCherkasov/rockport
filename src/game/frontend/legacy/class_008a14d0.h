#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A14D0 (constructor 0x00589600), as its
// methods read it. Offsets are from the body at 0x00574C20; the size is not
// known (no allocation site read).
// +0x28..+0x2A, +0x184 and +0x188 are from the constructor 0x00589600.
struct Class_008A14D0 {
    unsigned char pad_0[0xc];
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned char pad_1c[0xc];
    unsigned char field_28;
    unsigned char field_29;
    unsigned char field_2a;
    unsigned char pad_2b[0x159];
    void* field_184;
    void* field_188;
};
static_assert(offsetof(Class_008A14D0, field_c) == 0xc);
static_assert(offsetof(Class_008A14D0, field_10) == 0x10);
static_assert(offsetof(Class_008A14D0, field_14) == 0x14);
static_assert(offsetof(Class_008A14D0, field_18) == 0x18);
static_assert(offsetof(Class_008A14D0, field_28) == 0x28);
static_assert(offsetof(Class_008A14D0, field_29) == 0x29);
static_assert(offsetof(Class_008A14D0, field_2a) == 0x2a);
static_assert(offsetof(Class_008A14D0, field_184) == 0x184);
static_assert(offsetof(Class_008A14D0, field_188) == 0x188);

}  // namespace nfs::frontend
