#pragma once

namespace nfs::copy {

extern float frontendMasterVolumeInput __asm__("frontendMasterVolumeInput");

}  // namespace nfs::copy

namespace nfs::audio {

inline float& FrontendMasterVolumeInput() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<float*>(0x0091CEF8u);
#else
    return copy::frontendMasterVolumeInput;
#endif
}

}  // namespace nfs::audio
