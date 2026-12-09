#pragma once

#include "game/containers/linked_list.h"

namespace nfs::world {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern containers::NodeList collisionGridNodes __asm__("nfs_world_collision_grid_nodes");
}
#endif

__attribute__((always_inline)) inline containers::NodeList& CollisionGridNodes() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::collisionGridNodes;
#else
    return *reinterpret_cast<containers::NodeList*>(0x009b3930u);
#endif
}

}  // namespace nfs::world
