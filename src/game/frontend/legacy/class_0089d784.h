#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089D784. Offsets are from the bodies at
// 0x0052F710, 0x0052F750, 0x0052F770, 0x0052F7F0; the size is not known (no
// allocation site read).
// Further offsets are from the bodies at 0x0051F730.
struct Class_0089D784 {
    unsigned char pad_0[0xc];
    void* field_c;
    unsigned char pad_10[0x8];
    float field_18;
    float field_1c;
    unsigned char pad_20[0x14];
    unsigned char field_34;
    unsigned char pad_35[0x3];
    int field_38;
    void* field_3c;
};
static_assert(offsetof(Class_0089D784, field_c) == 0xc);
static_assert(offsetof(Class_0089D784, field_18) == 0x18);
static_assert(offsetof(Class_0089D784, field_1c) == 0x1c);
static_assert(offsetof(Class_0089D784, field_3c) == 0x3c);
static_assert(offsetof(Class_0089D784, field_34) == 0x34);
static_assert(offsetof(Class_0089D784, field_38) == 0x38);

}  // namespace nfs::frontend
