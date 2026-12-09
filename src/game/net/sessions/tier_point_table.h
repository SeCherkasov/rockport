#pragma once

namespace nfs::net {

struct TierPointTable {
    static constexpr int kListCount = 3;
    static constexpr int kEntriesPerList = 10;

    int entries[kListCount * kEntriesPerList];
};
static_assert(sizeof(TierPointTable) == 0x78);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
alignas(32) extern TierPointTable sessionTierPoints;
}  // namespace detail
#endif

inline TierPointTable& SessionTierPoints() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::sessionTierPoints;
#else
    return *reinterpret_cast<TierPointTable*>(0x009b3e20u);
#endif
}

}  // namespace nfs::net
