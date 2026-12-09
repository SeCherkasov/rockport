#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float frameDeltaScale __asm__("frameDeltaScale");

namespace raw {
extern unsigned char frameDeltaScale[] __asm__("frameDeltaScale");
}  // namespace raw

namespace at {
inline constexpr unsigned frameDeltaScale = 0x008a8ef4u;
}  // namespace at

}  // namespace nfs::copy
