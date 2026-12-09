#pragma once

#include <cstdint>

namespace nfs::anim {

struct ReverseSamplePolicy {
    std::uint8_t allowCachedFrame;
    std::uint8_t reserved[3];
};
static_assert(sizeof(ReverseSamplePolicy) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ReverseSamplePolicy reverseSamplePolicy __asm__("reverseSamplePolicy");
#endif

inline std::uint8_t& AllowCachedFrameWhenRewinding() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reverseSamplePolicy.allowCachedFrame;
#else
    return (*reinterpret_cast<ReverseSamplePolicy*>(0x008EE4E4u)).allowCachedFrame;
#endif
}

}  // namespace nfs::anim
