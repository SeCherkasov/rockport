#pragma once

namespace nfs::anim {

inline constexpr unsigned kSizedAllocationFreeListCount = 0x100;
using SizedAllocationFreeListHeads = unsigned[kSizedAllocationFreeListCount];
static_assert(sizeof(SizedAllocationFreeListHeads) == 0x400);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SizedAllocationFreeListHeads sizedAllocationFreeListHeads
    __asm__("sizedAllocationFreeListHeads");
#endif

inline SizedAllocationFreeListHeads& SizedAllocationFreeLists() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sizedAllocationFreeListHeads;
#else
    return *reinterpret_cast<SizedAllocationFreeListHeads*>(0x00911360u);
#endif
}

}  // namespace nfs::anim
