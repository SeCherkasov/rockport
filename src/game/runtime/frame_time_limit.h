#pragma once

#include <cstdint>

namespace nfs::runtime {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern std::uint32_t frameTimeLimitBits __asm__("frameTimeLimitBits");
#endif

inline std::uint32_t& FrameTimeLimitBits() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return frameTimeLimitBits;
#else
    return (*reinterpret_cast<std::uint32_t*>(0x008F8304u));
#endif
}

}  // namespace nfs::runtime
