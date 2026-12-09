#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {
extern NFS_COPY_READONLY Rdata_00892B90 roadblockDodgedEventName __asm__("roadblockDodgedEventName");
}  // namespace nfs::copy

namespace nfs::message {

inline const char* RoadblockDodgedEventName() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x00892B90u);
#else
    return copy::roadblockDodgedEventName.field_00;
#endif
}

}  // namespace nfs::message
