#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct TrackLoadTransitionFlag {
    uint32_t active;
    uint8_t unk_04[4];
};
static_assert(sizeof(TrackLoadTransitionFlag) == sizeof(Bss_00982D28));
extern TrackLoadTransitionFlag trackLoadTransitionFlag __asm__("trackLoadTransitionFlag");

namespace raw {
extern unsigned char trackLoadTransitionFlag[] __asm__("trackLoadTransitionFlag");
}  // namespace raw

namespace at {
inline constexpr unsigned trackLoadTransitionFlag = 0x00982D28u;
}  // namespace at
}  // namespace nfs::copy
