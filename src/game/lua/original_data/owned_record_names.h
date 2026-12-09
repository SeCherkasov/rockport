#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char speedDefaultBindingName[] __asm__("speedDefaultBindingName");
}  // namespace raw

namespace at {
inline constexpr unsigned speedDefaultBindingName = 0x008A6D60u;
}  // namespace at

}  // namespace nfs::copy
