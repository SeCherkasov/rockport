#pragma once

#include <cstddef>

namespace nfs::dead {

// The class whose vtable is at 0x0089D348, as its methods read it. The
// table is tied to the class: the constructors 0x0052C3F0 and 0x0058EEC0
// store it (at 0x0052C3F5 and 0x0058EEDE). The other bodies get `this`
// passed on from those; each link is checked against the original. Offsets
// are from the bodies at 0x00527B20, 0x0052C3F0, 0x0052C420, 0x0053E1D0,
// 0x005464E0, 0x0058EEC0; the size is not known (no allocation read).
struct Class_0089D348 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    void* field_c;
    unsigned char pad_10[0x4];
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
};
static_assert(offsetof(Class_0089D348, field_0) == 0x0);
static_assert(offsetof(Class_0089D348, field_c) == 0xc);
static_assert(offsetof(Class_0089D348, field_14) == 0x14);
static_assert(offsetof(Class_0089D348, field_18) == 0x18);
static_assert(offsetof(Class_0089D348, field_1c) == 0x1c);
static_assert(offsetof(Class_0089D348, field_20) == 0x20);
static_assert(offsetof(Class_0089D348, field_24) == 0x24);
static_assert(offsetof(Class_0089D348, field_28) == 0x28);

}  // namespace nfs::dead
