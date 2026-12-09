#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B7570 (0x007AA140, 0x007AA190 store it
// at +0x0). Offsets are from the bodies at 0x007AA140 and 0x007AA190; the
// size is not known (no allocation site read).
struct Class_008B7570 {
    unsigned field_0;
    unsigned char pad_4[0x4c];
    unsigned field_50;
};

static_assert(offsetof(Class_008B7570, field_0) == 0x0);
static_assert(offsetof(Class_008B7570, field_50) == 0x50);

}  // namespace nfs::frontend
