#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2078.
// The table holds 0x007EEABA.
// Offsets are from the body at 0x007EEABA;
// the size is not known.
struct Class_008C2078 {
    unsigned char pad_0[0x11];
    unsigned char field_11;
    unsigned char pad_12[0x2];
    void* field_14;
    unsigned char pad_18[0xc];
    unsigned field_24;
    unsigned char pad_28[0x10];
    unsigned long long field_38;
};

static_assert(offsetof(Class_008C2078, field_11) == 0x11);
static_assert(offsetof(Class_008C2078, field_14) == 0x14);
static_assert(offsetof(Class_008C2078, field_24) == 0x24);
static_assert(offsetof(Class_008C2078, field_38) == 0x38);

}  // namespace nfs::file
