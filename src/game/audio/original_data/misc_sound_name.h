#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char miscSoundName[4] __asm__("miscSoundName");

namespace raw {
extern unsigned char miscSoundName[] __asm__("miscSoundName");
}

namespace at {
inline constexpr unsigned miscSoundName = 0x00894b1cu;
}

}  // namespace nfs::copy
