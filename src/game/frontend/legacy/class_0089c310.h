#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089C310, as its methods read it. Read from
// the original: 0x0051ECA0 is slot 1 of the table. Offsets are from the bodies
// at 0x0051ECA0; the size is not known.
struct Class_0089C310 {
    unsigned char pad_0[0x14];
    void* field_14;
    void* field_18;
    void* field_1c;
    void* field_20;
};
static_assert(offsetof(Class_0089C310, field_14) == 0x14);
static_assert(offsetof(Class_0089C310, field_18) == 0x18);
static_assert(offsetof(Class_0089C310, field_1c) == 0x1c);
static_assert(offsetof(Class_0089C310, field_20) == 0x20);

}  // namespace nfs::frontend
