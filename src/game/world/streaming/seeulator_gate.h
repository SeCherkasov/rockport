#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern uint32_t seeulatorEnabledWord __asm__("seeulatorEnabledWord");

namespace raw {
extern unsigned char seeulatorEnabledWord[] __asm__("seeulatorEnabledWord");
}  // namespace raw

namespace at {
inline constexpr unsigned seeulatorEnabledWord = 0x009A3A48u;
}  // namespace at
}  // namespace nfs::copy
