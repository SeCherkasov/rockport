#pragma once

namespace nfs::render {

struct SkyLightingState;

SkyLightingState* InitializeSkyLightingState();
void ApplyXbox360NisWeather();
void ApplyXbox360NisTimeOfDay(const void* source);
void RestoreXbox360NisInputs();

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SkyLightingState* publishedSkyLightingState;
#endif

inline SkyLightingState*& SkyLightingStateSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return publishedSkyLightingState;
#else
    return *reinterpret_cast<SkyLightingState**>(0x009b392cu);
#endif
}
}  // namespace detail

inline SkyLightingState* CurrentSkyLightingState() {
    return detail::SkyLightingStateSlot();
}

inline SkyLightingState* ReadVolatileSkyLightingState() {
    SkyLightingState* volatile& observed = detail::SkyLightingStateSlot();
    return observed;
}

}  // namespace nfs::render
