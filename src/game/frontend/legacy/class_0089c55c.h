#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089C55C, as its methods read it. Read from
// the original: 0x00520750 is slot 3 of the table. Offsets are from the bodies
// at 0x00520750; the size is not known.
struct Class_0089C55C {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
};
static_assert(offsetof(Class_0089C55C, field_2c) == 0x2c);
static_assert(offsetof(Class_0089C55C, field_30) == 0x30);

}  // namespace nfs::frontend
