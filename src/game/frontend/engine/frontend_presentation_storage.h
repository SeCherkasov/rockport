#pragma once

#include <cstddef>

namespace nfs::copy {

extern float minimapArrowOffsetX __asm__("minimapArrowOffsetX");
extern float minimapArrowOffsetY __asm__("minimapArrowOffsetY");
extern float photoTrapSpeed __asm__("photoTrapSpeed");
extern float photoTrapBounty __asm__("photoTrapBounty");
struct FrontendLoadingAdvanceFlag {
    unsigned char value;
    unsigned char unk_01[3];
};
static_assert(sizeof(FrontendLoadingAdvanceFlag) == 4);
static_assert(offsetof(FrontendLoadingAdvanceFlag, value) == 0);

extern FrontendLoadingAdvanceFlag loadingScreenAdvanceFlag __asm__("loadingScreenAdvanceFlag");

}  // namespace nfs::copy

namespace nfs::frontend {

inline float& MinimapArrowOffsetX() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<float*>(0x0091CF04u);
#else
    return copy::minimapArrowOffsetX;
#endif
}

inline float& MinimapArrowOffsetY() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<float*>(0x0091CF08u);
#else
    return copy::minimapArrowOffsetY;
#endif
}

inline float& PhotoTrapSpeed() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<float*>(0x0091CF38u);
#else
    return copy::photoTrapSpeed;
#endif
}

inline float& PhotoTrapBounty() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<float*>(0x0091CF3Cu);
#else
    return copy::photoTrapBounty;
#endif
}

inline unsigned char& LoadingScreenMayAdvance() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<unsigned char*>(0x0091CF58u);
#else
    return copy::loadingScreenAdvanceFlag.value;
#endif
}

}  // namespace nfs::frontend
