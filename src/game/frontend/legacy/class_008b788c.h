#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B788C (the database glues it behind
// 0x008B7670). Offsets are from the bodies at 0x007AC3A0, 0x007AC450; `this` is the object
// itself in each. The size is not known (no allocation site read).
struct Class_008B788C {
    unsigned char pad_0[0x2a];
    unsigned char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    void* field_30;
};
static_assert(offsetof(Class_008B788C, field_2a) == 0x2a);
static_assert(offsetof(Class_008B788C, field_2c) == 0x2c);
static_assert(offsetof(Class_008B788C, field_30) == 0x30);

}  // namespace nfs::frontend
