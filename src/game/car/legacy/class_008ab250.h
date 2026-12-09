#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AB250, as its own method reads it. The
// constructor 0x006935A0 lays the table at +0x94 of its object; the struct is
// laid from that subobject (the `self` of its methods), not from the object's
// start. Offsets are from the body at 0x006A3B70; the size is not known.
struct Class_008AB250 {
    unsigned char pad_0[0xc];
    void* field_c;
};
static_assert(offsetof(Class_008AB250, field_c) == 0xc);

}  // namespace nfs::car
