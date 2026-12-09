#pragma once

#include "game/containers/linked_list.h"

namespace nfs::containers {

// Bind a static ring to the corresponding node release policy.
inline void ClearPooledStaticRing(Address storage) {
    reinterpret_cast<RingLinks*>(storage)->ClearPooled();
}

inline void ClearRuntimeStaticRing(Address storage) {
    reinterpret_cast<RingLinks*>(storage)->ClearRuntimeNodes();
}

}  // namespace nfs::containers
