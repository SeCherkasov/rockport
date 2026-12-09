#pragma once

namespace nfs::video {

inline constexpr unsigned Vp6FilterRowWidth = 8;
inline constexpr unsigned Vp6FilterScratchRows = 11;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern int vp6BlockFilterScratch[Vp6FilterScratchRows * Vp6FilterRowWidth];
}  // namespace detail
#endif

inline int* Vp6BlockFilterScratch() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vp6BlockFilterScratch;
#else
    return reinterpret_cast<int*>(0x009c1950u);
#endif
}

}  // namespace nfs::video
