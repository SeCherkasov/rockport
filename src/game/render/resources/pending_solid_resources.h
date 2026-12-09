#pragma once

#include "game/containers/linked_list.h"

namespace nfs::render {

// The pending model ring and the full material cleared by render setup.
struct PendingSolidResources {
    containers::RingLinks pendingModels;
    unsigned fallbackLightMaterial[0x2a];
};
static_assert(offsetof(PendingSolidResources, fallbackLightMaterial) == 8);
static_assert(sizeof(PendingSolidResources) == 0xb0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PendingSolidResources pendingSolidResources __asm__("pendingSolidResources");
#endif

[[gnu::always_inline]] inline PendingSolidResources& PendingSolidResourceStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return pendingSolidResources;
#else
    return *reinterpret_cast<PendingSolidResources*>(0x00917400u);
#endif
}

}  // namespace nfs::render
