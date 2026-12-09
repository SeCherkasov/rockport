#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {

struct CollectionHandle;
extern CollectionHandle sharedSurfaceHandle __asm__("sharedSurfaceHandle");

inline unsigned SharedSurfaceHandleAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_00988E80);
#else
    return NFS_ADDR(sharedSurfaceHandle);
#endif
}

inline unsigned SharedSurfaceCollectionAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_00988E80, 4);
#else
    return NFS_ADDR(sharedSurfaceHandle) + 4;
#endif
}

}  // namespace nfs::attrib
