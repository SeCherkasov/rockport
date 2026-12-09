#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089D768. Offsets are from the bodies at
// 0x0051F6C0; the size is not known (no allocation site read).
struct Class_0089D768 {
    unsigned char pad_0[0xc];
    void* field_c;
    unsigned char pad_10[0x24];
    unsigned char field_34;
    unsigned char pad_35[0x3];
    int field_38;
};
static_assert(offsetof(Class_0089D768, field_c) == 0xc);
static_assert(offsetof(Class_0089D768, field_34) == 0x34);
static_assert(offsetof(Class_0089D768, field_38) == 0x38);

}  // namespace nfs::frontend
