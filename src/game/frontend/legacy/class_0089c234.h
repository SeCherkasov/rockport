#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089C234 (stored by the constructors at
// 0x0051D2D0, 0x0051E2E0 and others), as its methods read it. Offsets are from
// the body at 0x005739D0; the size is not known (no allocation site read).
struct Class_0089C234 {
    unsigned char pad_0[0xc];
    void* field_c;
    void* field_10;
};

static_assert(offsetof(Class_0089C234, field_c) == 0xc);
static_assert(offsetof(Class_0089C234, field_10) == 0x10);

}  // namespace nfs::frontend
