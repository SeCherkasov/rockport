#pragma once

#include <cstddef>

namespace nfs::memory {

using BlockFillOperation = void*(void*, unsigned, unsigned);
using BlockCopyOperation = void*(void*, const void*, unsigned);

// The CPU selector publishes fill first and copy second. The naked callers
// dispatch through these two slots without changing their call frames.
struct PlatformBlockTransferPair {
    BlockFillOperation* volatile fill;
    BlockCopyOperation* volatile copy;
};
static_assert(sizeof(PlatformBlockTransferPair) == 0x08);
static_assert(offsetof(PlatformBlockTransferPair, fill) == 0x00);
static_assert(offsetof(PlatformBlockTransferPair, copy) == 0x04);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PlatformBlockTransferPair platformBlockTransferPair __asm__("platformBlockTransferPair");
#endif

inline PlatformBlockTransferPair& SelectedBlockTransfers() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return platformBlockTransferPair;
#else
    return *reinterpret_cast<PlatformBlockTransferPair*>(0x00907fa8u);
#endif
}

}  // namespace nfs::memory
