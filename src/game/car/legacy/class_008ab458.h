#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AB458, as its methods read it. The table
// holds the body 0x006A7F70 in slot 14. Offsets are from the body at
// 0x006A7F70 (this-flow attribution); the size is not known (no allocation
// site read).
struct Class_008AB458 {
    unsigned char pad_0[0x34];
    void* field_34;
    unsigned char pad_38[0xb4];
    void* field_ec;
};
static_assert(offsetof(Class_008AB458, field_34) == 0x34);
static_assert(offsetof(Class_008AB458, field_ec) == 0xec);

}  // namespace nfs::car
