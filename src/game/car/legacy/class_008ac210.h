#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AC210, as its methods read it. Read from
// the original: 0x006B5780 stores it at +0x00 (0x006B5786). Offsets are from
// the bodies at 0x006B5780; the size is not known.
struct Class_008AC210 {
    unsigned field_0;
    void* field_4;
};
static_assert(offsetof(Class_008AC210, field_0) == 0x0);
static_assert(offsetof(Class_008AC210, field_4) == 0x4);

}  // namespace nfs::car
