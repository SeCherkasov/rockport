#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089C8E0 (constructor 0x005216A0). Offsets
// are from the body at 0x00521710; the size is not known here.
struct Class_0089C8E0 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
};

static_assert(offsetof(Class_0089C8E0, field_2c) == 0x2c);
static_assert(offsetof(Class_0089C8E0, field_30) == 0x30);

}  // namespace nfs::frontend
