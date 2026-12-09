#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::audio::tunneldetail {
struct TunnelReverbPreset {
    std::int32_t firstLevel;
    std::int32_t firstUnshiftedLevel;
    std::int32_t secondLevel;
    std::int32_t secondUnshiftedLevel;
    std::int32_t requestDuration;
    std::int32_t reflectionDuration;
};
static_assert(sizeof(TunnelReverbPreset) == 0x18);
static_assert(offsetof(TunnelReverbPreset, secondLevel) == 0x08);
static_assert(offsetof(TunnelReverbPreset, requestDuration) == 0x10);
static_assert(offsetof(TunnelReverbPreset, reflectionDuration) == 0x14);

using TunnelReverbPresets = TunnelReverbPreset[12];
static_assert(sizeof(TunnelReverbPresets) == 0x120);
extern const TunnelReverbPresets kTunnelReverbPresets;

inline const TunnelReverbPreset& ReverbPreset(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kTunnelReverbPresets[index];
#else
    return *reinterpret_cast<const TunnelReverbPreset*>(
        0x008f2140u + index * sizeof(TunnelReverbPreset));
#endif
}
}  // namespace nfs::audio::tunneldetail
