#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern Bss_009B0FA0 onlineManagerStorage __asm__("onlineManagerStorage");

namespace raw {
extern unsigned char onlineManagerStorage[] __asm__("onlineManagerStorage");
}  // namespace raw

namespace at {
inline constexpr unsigned onlineManagerStorage = 0x009B0FA0u;
}  // namespace at
}  // namespace nfs::copy
