#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A1140, as its methods read it. The
// constructor 0x00580DE0 stores the table at +0 (at 0x00580DEA). Offsets are
// from the bodies at 0x00580DE0, 0x00580E20 (this-flow attribution); the
// size is not known (no allocation site read).
struct Class_008A1140 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned char field_8;
};
static_assert(offsetof(Class_008A1140, field_0) == 0x0);
static_assert(offsetof(Class_008A1140, field_8) == 0x8);

}  // namespace nfs::frontend
