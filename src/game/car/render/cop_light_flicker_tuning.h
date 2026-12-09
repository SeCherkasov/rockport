#pragma once

#include <cstdint>

namespace nfs::car {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern float copLightFlickerMultiplier __asm__("copLightFlickerMultiplier");
extern float copLightFlickerScale __asm__("copLightFlickerScale");
extern std::int32_t copLightFlickerPeriod __asm__("copLightFlickerPeriod");
#endif

inline float CopLightFlickerMultiplier() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return copLightFlickerMultiplier;
#else
    return *reinterpret_cast<const float*>(0x00903534u);
#endif
}

inline float CopLightFlickerScale() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return copLightFlickerScale;
#else
    return *reinterpret_cast<const float*>(0x00903538u);
#endif
}

inline const std::int32_t& CopLightFlickerPeriod() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return copLightFlickerPeriod;
#else
    return *reinterpret_cast<const std::int32_t*>(0x0090353Cu);
#endif
}

inline std::int32_t ReadCopLightFlickerPeriod() {
    return static_cast<const volatile std::int32_t&>(CopLightFlickerPeriod());
}

}  // namespace nfs::car
