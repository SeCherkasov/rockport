#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A139C (0x00574290, 0x005742D0,
// 0x005743F0 are slots of it). Offsets are from the bodies at 0x005742D0 and
// 0x005743F0; the size is not known (no allocation site read).
struct Class_008A139C {
    unsigned char pad_0[0xc];
    float field_c;
    float field_10;
    unsigned char pad_14[0x8];
    float field_1c;
    float field_20;
    void* field_24;
    unsigned char pad_28[0x8];
    float field_30;
    float field_34;
};

static_assert(offsetof(Class_008A139C, field_c) == 0xc);
static_assert(offsetof(Class_008A139C, field_10) == 0x10);
static_assert(offsetof(Class_008A139C, field_1c) == 0x1c);
static_assert(offsetof(Class_008A139C, field_20) == 0x20);
static_assert(offsetof(Class_008A139C, field_24) == 0x24);
static_assert(offsetof(Class_008A139C, field_30) == 0x30);
static_assert(offsetof(Class_008A139C, field_34) == 0x34);

}  // namespace nfs::frontend
