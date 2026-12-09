#pragma once

namespace nfs::video {

using CacheCrcTable = unsigned[256];
static_assert(sizeof(CacheCrcTable) == 1024);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CacheCrcTable cacheCrcTable __asm__("cacheCrcTable");
#endif

inline const unsigned* CacheCrcWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cacheCrcTable;
#else
    return reinterpret_cast<const unsigned*>(0x00908248u);
#endif
}

}  // namespace nfs::video
