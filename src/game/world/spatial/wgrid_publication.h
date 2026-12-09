#pragma once

#include <cstddef>

namespace nfs::world {

struct WGrid;

struct WGridPublication {
    WGrid* activeGrid;
    void* sourceChunk;
};
static_assert(offsetof(WGridPublication, activeGrid) == 0);
static_assert(offsetof(WGridPublication, sourceChunk) == 4);
static_assert(sizeof(WGridPublication) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern WGridPublication wGridPublication __asm__("nfs_world_grid_publication");
}  // namespace detail
#endif

inline __attribute__((always_inline)) WGridPublication& PublishedWGrid() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::wGridPublication;
#else
    return *reinterpret_cast<WGridPublication*>(0x009b38a8u);
#endif
}

}  // namespace nfs::world
