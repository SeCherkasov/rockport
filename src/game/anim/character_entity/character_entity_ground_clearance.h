#pragma once

#include <bit>
#include <cstdint>

namespace nfs::anim::detail {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) inline constexpr float kGroundClearance =
    std::bit_cast<float>(std::uint32_t{0x3d4ccccd});
#endif

inline const volatile float& GroundClearance() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kGroundClearance;
#else
    return *reinterpret_cast<const volatile float*>(0x00893330u);
#endif
}

}  // namespace nfs::anim::detail
