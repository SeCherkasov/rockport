#pragma once

namespace nfs::world {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned rainUpdatesEnabled __asm__("rainUpdatesEnabled");
extern float rainDropHeightSpan __asm__("rainDropHeightSpan");
#endif

[[gnu::always_inline]] inline unsigned& RainUpdatesEnabled() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return rainUpdatesEnabled;
#else
    return *reinterpret_cast<unsigned*>(0x008f86e4u);
#endif
}

[[gnu::always_inline]] inline float& RainDropHeightSpan() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return rainDropHeightSpan;
#else
    return *reinterpret_cast<float*>(0x00904a68u);
#endif
}

}  // namespace nfs::world
