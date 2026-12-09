#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089C2DC, as its methods read it. Read from
// the original: 0x0051E480 is slot 1 of the table. Offsets are from the bodies
// at 0x0051E480; the size is not known.
struct Class_0089C2DC {
    unsigned char pad_0[0x14];
    void* field_14;
    void* field_18;
    void* field_1c;
    void* field_20;
    void* field_24;
    void* field_28;
    void* field_2c;
};
static_assert(offsetof(Class_0089C2DC, field_14) == 0x14);
static_assert(offsetof(Class_0089C2DC, field_18) == 0x18);
static_assert(offsetof(Class_0089C2DC, field_1c) == 0x1c);
static_assert(offsetof(Class_0089C2DC, field_20) == 0x20);
static_assert(offsetof(Class_0089C2DC, field_24) == 0x24);
static_assert(offsetof(Class_0089C2DC, field_28) == 0x28);
static_assert(offsetof(Class_0089C2DC, field_2c) == 0x2c);

}  // namespace nfs::frontend
