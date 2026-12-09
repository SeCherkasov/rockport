#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char gameplayTriggerBaseTable[] __asm__("gameplayTriggerBaseTable");
extern unsigned char gameplayActivityBaseTable[] __asm__("gameplayActivityBaseTable");
}  // namespace raw

namespace at {
inline constexpr unsigned gameplayTriggerBaseTable = 0x008A3A84u;
inline constexpr unsigned gameplayActivityBaseTable = 0x008A3AE0u;
}  // namespace at

}  // namespace nfs::copy
