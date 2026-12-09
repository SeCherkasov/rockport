#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// CSTATEMGR_AICar, as its methods read it. Offsets are from the bodies at
// 0x004F3000. The installed manager table is 0x00898D24; this view
// makes no claim about the complete allocation.
struct CSTATEMGR_AICar {
    // Native S4 is unused; the table callback is TC1/void with RET4.
    static void NFS_THISCALL EnterWorld(CSTATEMGR_AICar*, unsigned unused)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned char pad_0[0x18];
    unsigned char field_18;
};
static_assert(offsetof(CSTATEMGR_AICar, field_18) == 0x18);

}  // namespace nfs::audio
