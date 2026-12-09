#pragma once

#include <cstddef>

namespace nfs::frontend {

// RepSheetIcon, as its methods read it. Offsets are from the bodies at
// 0x00511520; the size is not known (no allocation site read).
struct RepSheetIcon {
    unsigned char pad_0[0x4c];
    unsigned field_4c;
};
static_assert(offsetof(RepSheetIcon, field_4c) == 0x4c);

}  // namespace nfs::frontend
