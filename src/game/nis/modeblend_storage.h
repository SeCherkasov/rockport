#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern NFS_COPY_READONLY Rdata_008B268C nisModeBlendCompletionRatio __asm__("nisModeBlendCompletionRatio");

namespace raw {
extern unsigned char nisModeBlendCompletionRatio[] __asm__("nisModeBlendCompletionRatio");
}

namespace at {
inline constexpr unsigned nisModeBlendCompletionRatio = 0x008B268Cu;
}

}  // namespace nfs::copy
