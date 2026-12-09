#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A0F3C (0x0058E8F0 and 0x0058E940 store
// it in [this]), as its methods read it. Offsets are from the body at
// 0x0056AC20; the size is not known (no allocation site read).
// The fields +0x0, +0x30 are read by the body at 0x0057D970 (this-flow
// attribution).
struct Class_008A0F3C {
    unsigned field_0;
    unsigned char pad_4[0xc];
    void* field_10;
    unsigned char pad_14[0x1c];
    void* field_30;
    unsigned char pad_34[0x4];
    const char* field_38;
    unsigned char pad_3c[0x8];
    void* field_44;
    void* field_48;
};

static_assert(offsetof(Class_008A0F3C, field_0) == 0x0);
static_assert(offsetof(Class_008A0F3C, field_10) == 0x10);
static_assert(offsetof(Class_008A0F3C, field_30) == 0x30);
static_assert(offsetof(Class_008A0F3C, field_38) == 0x38);
static_assert(offsetof(Class_008A0F3C, field_44) == 0x44);
static_assert(offsetof(Class_008A0F3C, field_48) == 0x48);

}  // namespace nfs::frontend
