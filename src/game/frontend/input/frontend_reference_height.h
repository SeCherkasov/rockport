#pragma once

namespace nfs::frontend {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const float frontendReferenceHalfHeight __asm__("frontendReferenceHalfHeight");
#endif

[[gnu::always_inline]] inline const float& FrontendReferenceHalfHeight() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return frontendReferenceHalfHeight;
#else
    return *reinterpret_cast<const float*>(0x00894b38u);
#endif
}

}  // namespace nfs::frontend
