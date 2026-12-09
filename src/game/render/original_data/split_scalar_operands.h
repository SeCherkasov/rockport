#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float screenPassWideScale __asm__("screenPassWideScale");

namespace raw {
extern unsigned char screenPassWideScale[] __asm__("screenPassWideScale");
}  // namespace raw

namespace at {
inline constexpr unsigned screenPassWideScale = 0x008af2b8u;
}  // namespace at

}  // namespace nfs::copy
