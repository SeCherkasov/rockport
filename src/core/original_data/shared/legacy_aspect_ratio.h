#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float legacyFourThreeAspectRatio __asm__("legacyFourThreeAspectRatio");

namespace raw {
extern unsigned char legacyFourThreeAspectRatio[] __asm__("legacyFourThreeAspectRatio");
}

namespace at {
inline constexpr unsigned legacyFourThreeAspectRatio = 0x00894b18u;
}

}  // namespace nfs::copy
