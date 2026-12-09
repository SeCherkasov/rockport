#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char downDirectionToken[] __asm__("downDirectionToken");
extern unsigned char rankingSortUpToken[] __asm__("rankingSortUpToken");
}  // namespace raw

namespace at {
inline constexpr unsigned downDirectionToken = 0x0089e38cu;
inline constexpr unsigned rankingSortUpToken = 0x0089e394u;
}  // namespace at

}  // namespace nfs::copy
