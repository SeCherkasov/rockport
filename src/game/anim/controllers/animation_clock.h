#pragma once

namespace nfs::anim {

inline constexpr float kAnimationFramesPerSecond = 30.0f;

// Keep a single-precision memory operand for the existing x87 operations.
inline const volatile float& AnimationFramesPerSecond() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<const volatile float*>(0x0089309cu);
#else
    return kAnimationFramesPerSecond;
#endif
}

}  // namespace nfs::anim
