#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char smackableFactoryName[] __asm__("smackableFactoryName");
}  // namespace raw

namespace at {
inline constexpr unsigned smackableFactoryName = 0x008A7C9Cu;
}  // namespace at

}  // namespace nfs::copy
