#pragma once

namespace nfs::world {

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned worldStreamingDepth __asm__("worldStreamingDepth");
#endif
}  // namespace detail

// Region streaming balances the nesting depth. Object packages test for zero.
inline unsigned& WorldStreamingDepth() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::worldStreamingDepth;
#else
    return *reinterpret_cast<unsigned*>(0x00915fd8u);
#endif
}

}  // namespace nfs::world
