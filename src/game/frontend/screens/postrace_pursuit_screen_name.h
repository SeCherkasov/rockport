#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char postRacePursuitScreenName[24] __asm__("postRacePursuitScreenName");

namespace raw {
extern unsigned char postRacePursuitScreenName[] __asm__("postRacePursuitScreenName");
}
namespace at {
inline constexpr unsigned postRacePursuitScreenName = 0x008a2ab8u;
}
}  // namespace nfs::copy
