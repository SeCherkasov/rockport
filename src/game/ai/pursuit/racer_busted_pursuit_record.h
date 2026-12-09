#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {
extern NFS_COPY_READONLY Rdata_00892FC4 racerBustedPursuitRecord __asm__("racerBustedPursuitRecord");
}  // namespace nfs::copy

namespace nfs::ai {

inline const ::nfs::copy::Rdata_00892FC4& RacerBustedPursuitRecord() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<::nfs::copy::Rdata_00892FC4*>(0x00892FC4u);
#else
    return copy::racerBustedPursuitRecord;
#endif
}

}  // namespace nfs::ai
