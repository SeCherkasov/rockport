#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern NFS_COPY_READONLY Rdata_008B0648 pathFinderActivityName __asm__("pathFinderActivityName");
extern NFS_COPY_READONLY Rdata_008B0654 gameplayActivityName __asm__("gameplayActivityName");

namespace raw {
extern unsigned char pathFinderActivityName[] __asm__("pathFinderActivityName");
extern unsigned char gameplayActivityName[] __asm__("gameplayActivityName");
}

namespace at {
inline constexpr unsigned pathFinderActivityName = 0x008B0648u;
inline constexpr unsigned gameplayActivityName = 0x008B0654u;
}

}  // namespace nfs::copy
