#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {
extern NFS_COPY_READONLY Rdata_008933DC blacklistIntroNisName __asm__("blacklistIntroNisName");
}  // namespace nfs::copy

namespace nfs::nis {

inline const char* BlacklistIntroNisName() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x008933DCu);
#else
    return copy::blacklistIntroNisName.field_00;
#endif
}

}  // namespace nfs::nis
