#pragma once

#include <cstdint>

namespace nfs::car {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern std::uint32_t nisCarLightSizeBits __asm__("nisCarLightSizeBits");
#endif

inline std::uint32_t& NisCarLightSizeBits() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return nisCarLightSizeBits;
#else
    return (*reinterpret_cast<std::uint32_t*>(0x00903548u));
#endif
}

}  // namespace nfs::car
