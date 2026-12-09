#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// Stable activity registry names, used by AI and simulation registration.
extern NFS_COPY_READONLY char avoidableManagerActivityName[20] __asm__("avoidableManagerActivityName");
extern NFS_COPY_READONLY char aiPursuitActivityName[12] __asm__("aiPursuitActivityName");

namespace raw {
extern unsigned char avoidableManagerActivityName[] __asm__("avoidableManagerActivityName");
extern unsigned char aiPursuitActivityName[] __asm__("aiPursuitActivityName");
}

namespace at {
inline constexpr unsigned avoidableManagerActivityName = 0x00890D20u;
inline constexpr unsigned aiPursuitActivityName = 0x008915E4u;
}

}  // namespace nfs::copy
