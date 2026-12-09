#pragma once

#include <cstdint>

namespace nfs::math {

extern const float fixedPoint16Scale __asm__("nfs_fixed_point16_scale");

inline std::uintptr_t FixedPoint16ScaleAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return 0x00893348u;
#else
    return reinterpret_cast<std::uintptr_t>(&fixedPoint16Scale);
#endif
}

inline const float& FixedPoint16Scale() {
    return *reinterpret_cast<const float*>(FixedPoint16ScaleAddress());
}

}  // namespace nfs::math

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_FIXED_POINT16_SCALE_ASM "0x00893348"
#else
#define NFS_FIXED_POINT16_SCALE_ASM "nfs_fixed_point16_scale"
#endif
