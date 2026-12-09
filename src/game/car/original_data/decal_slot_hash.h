#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern uint32_t decalSlotHash __asm__("decalSlotHash");

namespace raw {
extern unsigned char decalSlotHash[] __asm__("decalSlotHash");
}  // namespace raw

namespace at {
inline constexpr unsigned decalSlotHash = 0x009B3674u;
}  // namespace at
}  // namespace nfs::copy
