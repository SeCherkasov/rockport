#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern uint32_t screenshotRequested __asm__("screenshotRequested");

namespace raw {
extern unsigned char screenshotRequested[] __asm__("screenshotRequested");
}  // namespace raw

namespace at {
inline constexpr unsigned screenshotRequested = 0x00982BF8u;
}  // namespace at
}  // namespace nfs::copy
