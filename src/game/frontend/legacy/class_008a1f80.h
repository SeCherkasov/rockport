#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A1F80 (stored at +0x0 by 0x0059D460),
// as its methods read it. Offsets are from the body at 0x00594A90; the size
// is not known (no allocation site read).
struct Class_008A1F80 {
    unsigned char pad_0[0x34];
    void* field_34;
};

static_assert(offsetof(Class_008A1F80, field_34) == 0x34);

}  // namespace nfs::frontend
