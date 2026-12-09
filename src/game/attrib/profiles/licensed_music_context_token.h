#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char licensedMusicAllContextsToken[4] __asm__("licensedMusicAllContextsToken");

namespace raw {
extern unsigned char licensedMusicAllContextsToken[] __asm__("licensedMusicAllContextsToken");
}
namespace at {
inline constexpr unsigned licensedMusicAllContextsToken = 0x008a2ad0u;
}
}  // namespace nfs::copy
