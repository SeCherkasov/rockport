#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AC754, as its methods read it. The
// table: the instructions at 0x006B69BF, 0x006B8D08 carry it as an
// immediate; its slot 12 is 0x0069CFE0. Offsets are from the body at
// 0x0069CFE0; the size is not known.
struct Class_008AC754 {
    unsigned char pad_0[0x34];
    void* field_34;
};
static_assert(offsetof(Class_008AC754, field_34) == 0x34);

}  // namespace nfs::car
