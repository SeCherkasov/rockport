#pragma once

namespace nfs::world {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern int sceneryBucketRetentionMode __asm__("sceneryBucketRetentionMode");
#endif

inline int& SceneryBucketRetentionMode() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sceneryBucketRetentionMode;
#else
    return *reinterpret_cast<int*>(0x00903160u);
#endif
}

}  // namespace nfs::world
