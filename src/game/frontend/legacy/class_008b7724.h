#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B7724 (the database glues it behind
// 0x008B7670). Offsets are from the bodies at 0x007ABE20; `this` is the object
// itself in each. The size is not known (no allocation site read).
struct Class_008B7724 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
};
static_assert(offsetof(Class_008B7724, field_2c) == 0x2c);
static_assert(offsetof(Class_008B7724, field_30) == 0x30);

}  // namespace nfs::frontend
