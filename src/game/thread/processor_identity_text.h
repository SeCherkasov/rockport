#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::thread {

using AmdVendorText = char[20];
extern NFS_COPY_READONLY AmdVendorText amdVendorText __asm__("amdVendorText");

inline const char* AmdVendor() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008B9214));
#else
    return amdVendorText;
#endif
}

using IntelVendorText = char[16];
using PentiumFourText = char[12];
extern NFS_COPY_READONLY IntelVendorText intelVendorText __asm__("intelVendorText");
extern NFS_COPY_READONLY PentiumFourText pentiumFourText __asm__("pentiumFourText");

inline const char* IntelVendor() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F40));
#else
    return intelVendorText;
#endif
}

inline const char* PentiumFour() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F98));
#else
    return pentiumFourText;
#endif
}

}  // namespace nfs::thread
