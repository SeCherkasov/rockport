#pragma once

#include <cstddef>

namespace nfs::anim {

// EAGL4Anim::DeltaCompressedData (written EAGL4Anim_DeltaCompressedData), as
// its methods read it. Offsets are from the bodies at 0x0048FF00, 0x00490370,
// 0x004909F0, 0x00490E70; the size is not known (no allocation site read).
struct EAGL4Anim_DeltaCompressedData {
    unsigned short field_0;
    unsigned char field_2;
};

static_assert(offsetof(EAGL4Anim_DeltaCompressedData, field_0) == 0x0);
static_assert(offsetof(EAGL4Anim_DeltaCompressedData, field_2) == 0x2);

}  // namespace nfs::anim
