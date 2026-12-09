#pragma once

#if defined(__x86_64__)
#include "game/array/car_sound_state_update.h"
#else

#include <cstddef>

namespace nfs::array {

// CSTATEMGR_CarState, as its methods read it. Offsets are from the bodies at
// 0x004E6330; the size is not known (no constructor read). A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct CSTATEMGR_CarState {
    unsigned char pad_0[0x10];
    void* field_10;
    unsigned char pad_14[0x8];
    unsigned field_1c;
    float field_20;
};
static_assert(offsetof(CSTATEMGR_CarState, field_10) == 0x10);
static_assert(offsetof(CSTATEMGR_CarState, field_1c) == 0x1c);
static_assert(offsetof(CSTATEMGR_CarState, field_20) == 0x20);

}  // namespace nfs::array

#endif
