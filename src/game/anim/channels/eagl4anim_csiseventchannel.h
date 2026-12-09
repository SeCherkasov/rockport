#pragma once

#include <cstddef>

namespace nfs::anim {

// EAGL4Anim::CsisEventChannel (written EAGL4Anim_CsisEventChannel), as its
// methods read it. Offsets are from the bodies at 0x0048F830, 0x0048F990; the
// size is not known (no allocation site read).
struct EAGL4Anim_CsisEventChannel {
    unsigned char pad_0[0x4];
    int field_4;
    unsigned char* field_8;
    unsigned char pad_c[0x4];
    unsigned char* field_10;
};

static_assert(offsetof(EAGL4Anim_CsisEventChannel, field_4) == 0x4);
static_assert(offsetof(EAGL4Anim_CsisEventChannel, field_8) == 0x8);
static_assert(offsetof(EAGL4Anim_CsisEventChannel, field_10) == 0x10);

}  // namespace nfs::anim
