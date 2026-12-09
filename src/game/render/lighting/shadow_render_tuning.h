#pragma once

#include <array>
#include <cstdint>

namespace nfs::render::shadow_tuning {

inline constexpr std::array kViewAngles{10.0f, 3.0f, 17.0f};

inline float ViewAngle(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kViewAngles[index];
#else
    return *reinterpret_cast<const volatile float*>(0x008faee0u + index * 0x14u);
#endif
}

inline std::uint32_t NearClipWord() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return 0x44ce4000u;
#else
    return *reinterpret_cast<const volatile std::uint32_t*>(0x008faec0u);
#endif
}

inline std::uint32_t FarClipWord() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return 0x450ca000u;
#else
    return *reinterpret_cast<const volatile std::uint32_t*>(0x008faec4u);
#endif
}

inline bool DetailedSceneryMeshesEnabled() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return true;
#else
    return *reinterpret_cast<const volatile std::uint32_t*>(0x008faeccu) != 0;
#endif
}

inline bool DepthPassEnabled() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return true;
#else
    return *reinterpret_cast<const volatile std::uint8_t*>(0x008faed0u) != 0;
#endif
}

}  // namespace nfs::render::shadow_tuning
