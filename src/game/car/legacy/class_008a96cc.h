#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008A96CC, as its methods read it. Offsets are
// from the bodies at 0x0066FC20 (stores the table at +0x00), 0x0066FC40
// (stores the table at +0x00); the size is not known (no allocation site
// read).
struct Class_008A96CC {
    unsigned field_0;
    void* field_4;
};

static_assert(offsetof(Class_008A96CC, field_0) == 0x0);
static_assert(offsetof(Class_008A96CC, field_4) == 0x4);

}  // namespace nfs::car
