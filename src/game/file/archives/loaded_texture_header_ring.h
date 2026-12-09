#pragma once

#include "game/containers/linked_list.h"

namespace nfs::file {

static_assert(sizeof(containers::RingLinks) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern containers::RingLinks loadedTextureHeaderRing __asm__("loadedTextureHeaderRing");
#endif

[[gnu::always_inline]] inline containers::RingLinks& LoadedTextureHeaderRing() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return loadedTextureHeaderRing;
#else
    return *reinterpret_cast<containers::RingLinks*>(0x009173f8u);
#endif
}

}  // namespace nfs::file
