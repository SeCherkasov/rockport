#pragma once

#include <cstddef>

namespace nfs::frontend {

// ERaceSheetOn, as its methods read it. Offsets are from the bodies at
// 0x00624360; the size is not known.
struct ERaceSheetOn {
    unsigned field_0;
    unsigned field_4;
    int field_8;
};
static_assert(offsetof(ERaceSheetOn, field_0) == 0x0);
static_assert(offsetof(ERaceSheetOn, field_4) == 0x4);
static_assert(offsetof(ERaceSheetOn, field_8) == 0x8);

}  // namespace nfs::frontend
