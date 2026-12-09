#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::str::format {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(4) inline constexpr unsigned short kWideNullArgument[8] = {
    '(', 'n', 'u', 'l', 'l', ')', 0, 0
};
static_assert(sizeof(kWideNullArgument) == 0x10);
#endif

inline const char* NarrowNullArgument() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    // The allocation library shares the original narrow spelling.
    return ::nfs::copy::rdata_008941C8.field_00;
#else
    return *reinterpret_cast<const char* const*>(0x00906ab0u);
#endif
}

inline const unsigned short* WideNullArgument() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kWideNullArgument;
#else
    return *reinterpret_cast<const unsigned short* const*>(0x00906ab4u);
#endif
}

}  // namespace nfs::str::format
