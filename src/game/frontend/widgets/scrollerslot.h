#pragma once

#include <cstddef>

namespace nfs::frontend {

// ScrollerSlot, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct ScrollerSlot {
    unsigned char pad_0[0xc];
    void* field_c;
    unsigned char pad_10[0x4];
    void* field_14;
};
static_assert(offsetof(ScrollerSlot, field_c) == 0xc);
static_assert(offsetof(ScrollerSlot, field_14) == 0x14);

}  // namespace nfs::frontend
