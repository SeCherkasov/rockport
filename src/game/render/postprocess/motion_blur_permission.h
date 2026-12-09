#pragma once

namespace nfs::render {

struct MotionBlurPermission {
    unsigned char allowed;
    unsigned char reserved[3];
};
static_assert(sizeof(MotionBlurPermission) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MotionBlurPermission motionBlurPermission __asm__("motionBlurPermission");
#endif

inline unsigned char& NISMotionBlurPermission() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return motionBlurPermission.allowed;
#else
    return reinterpret_cast<MotionBlurPermission*>(0x008f9b28u)->allowed;
#endif
}

}  // namespace nfs::render
