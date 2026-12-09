#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {
extern NFS_COPY_READONLY Rdata_008936E8 animationBankDispatchTables __asm__("animationBankDispatchTables");
}  // namespace nfs::copy

namespace nfs::anim {

inline unsigned AnimationBankDispatchTableAddress(unsigned firstSlot = 0) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return 0x008936E8u + firstSlot * sizeof(NfsCodePtr);
#else
    return reinterpret_cast<unsigned>(&copy::animationBankDispatchTables[firstSlot]);
#endif
}

}  // namespace nfs::anim
