#pragma once

namespace nfs::render {
namespace frame_render_flags {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned char environmentViewsNeedClear;
extern unsigned char skyLayerUsesSinglePass;
extern unsigned char frameTintPending;
extern unsigned char displayModeChangePending;
#endif

inline volatile unsigned char& EnvironmentViewsNeedClear() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return environmentViewsNeedClear;
#else
    return *reinterpret_cast<volatile unsigned char*>(0x00982BACu);
#endif
}

inline volatile unsigned char& SkyLayerUsesSinglePass() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return skyLayerUsesSinglePass;
#else
    return *reinterpret_cast<volatile unsigned char*>(0x00982BADu);
#endif
}

inline volatile unsigned char& FrameTintPending() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return frameTintPending;
#else
    return *reinterpret_cast<volatile unsigned char*>(0x00982C38u);
#endif
}

inline volatile unsigned char& DisplayModeChangePending() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return displayModeChangePending;
#else
    return *reinterpret_cast<volatile unsigned char*>(0x00982C39u);
#endif
}

}  // namespace frame_render_flags
}  // namespace nfs::render
