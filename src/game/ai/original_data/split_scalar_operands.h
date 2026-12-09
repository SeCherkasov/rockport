#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float aiFloat900 __asm__("aiFloat900");

namespace raw {
extern unsigned char aiFloat900[] __asm__("aiFloat900");
}  // namespace raw

namespace at {
inline constexpr unsigned aiFloat900 = 0x008affe8u;
}  // namespace at

}  // namespace nfs::copy
