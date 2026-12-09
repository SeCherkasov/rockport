#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089DCAC, as its methods read it. The
// table: the constructor 0x00535CD0 stores it at +0x0 (0x00535CDE). Offsets
// are from the body at 0x00535CD0; the size is not known.
struct Class_0089DCAC {
    unsigned field_0;
    unsigned char pad_4[0x8];
    void* field_c;
    unsigned char pad_10[0x4];
    unsigned char field_14;
    unsigned char pad_15[0x3];
    unsigned field_18;
    unsigned char field_1c;
};
static_assert(offsetof(Class_0089DCAC, field_0) == 0x0);
static_assert(offsetof(Class_0089DCAC, field_c) == 0xc);
static_assert(offsetof(Class_0089DCAC, field_14) == 0x14);
static_assert(offsetof(Class_0089DCAC, field_18) == 0x18);
static_assert(offsetof(Class_0089DCAC, field_1c) == 0x1c);

}  // namespace nfs::frontend
