#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char doorSceneryGroupName[] __asm__("doorSceneryGroupName");
}  // namespace raw

namespace at {
inline constexpr unsigned doorSceneryGroupName = 0x008A8984u;
}  // namespace at

}  // namespace nfs::copy
