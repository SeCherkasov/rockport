#pragma once

#include <cstddef>

namespace nfs::world {

// Borrowed track zones, one slot for each tunnel-effect view.
struct TunnelZoneCache {
    void* zones[2];

    static TunnelZoneCache& Get();

    void Clear() volatile {
        zones[0] = nullptr;
        zones[1] = nullptr;
    }
};
static_assert(sizeof(TunnelZoneCache) == 0x8);
static_assert(alignof(TunnelZoneCache) == 0x4);
static_assert(offsetof(TunnelZoneCache, zones[1]) == 0x4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern TunnelZoneCache tunnelZoneCache;
}
#endif

inline TunnelZoneCache& TunnelZoneCache::Get() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::tunnelZoneCache;
#else
    return *reinterpret_cast<TunnelZoneCache*>(0x009a3a24u);
#endif
}

}  // namespace nfs::world
