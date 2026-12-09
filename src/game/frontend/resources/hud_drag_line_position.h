#pragma once

namespace nfs::frontend {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const float hudDragMiddleBandNormalFallback __asm__("hudDragMiddleBandNormalFallback");
#endif

[[gnu::always_inline]] inline const float& HudDragMiddleBandNormalFallback() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return hudDragMiddleBandNormalFallback;
#else
    return *reinterpret_cast<const float*>(0x008a0e50u);
#endif
}

}  // namespace nfs::frontend
