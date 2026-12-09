#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x0089983C, as its methods read it. Offsets
// are from the bodies at 0x004E6CD0, 0x004E6D00; the size is not known (no
// constructor read).
// The fields at +0x10, +0x14, +0x28, +0x30 are from the body at 0x004EFBE0.
struct Class_0089983C {
    unsigned char pad_0[0x10];
    void* field_10;
    void* field_14;
    unsigned char pad_18[0x10];
    void* field_28;
    void* field_2c;
    int field_30;
    unsigned char field_34;
};
static_assert(offsetof(Class_0089983C, field_10) == 0x10);
static_assert(offsetof(Class_0089983C, field_14) == 0x14);
static_assert(offsetof(Class_0089983C, field_28) == 0x28);
static_assert(offsetof(Class_0089983C, field_2c) == 0x2c);
static_assert(offsetof(Class_0089983C, field_30) == 0x30);
static_assert(offsetof(Class_0089983C, field_34) == 0x34);

}  // namespace nfs::audio
