#pragma once

#include <cstdint>

namespace nfs::frontend {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern std::uint32_t hudCustomizationIndex __asm__("hudCustomizationIndex");
#endif

inline std::uint32_t& HudCustomizationIndex() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return hudCustomizationIndex;
#else
    return (*reinterpret_cast<std::uint32_t*>(0x008F3C44u));
#endif
}

}  // namespace nfs::frontend
