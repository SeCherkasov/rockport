#pragma once

#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

// Retail installs these tables in Audio arrays, source entries and effects.
// Generic array callbacks and the proximity list allocator use the same tables.
inline constexpr auto kMomentStreamArrayDispatch = NFS_COPY_LOCATION(rdata_00899200);
inline constexpr auto kEngineSoundPairsDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x18);
inline constexpr auto kEngineSoundKeysDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x30);
inline constexpr auto kAssignedSoundOwnersDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x48);
inline constexpr auto kProximityArrayBaseDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x60);
inline constexpr auto kProximityEntryBaseDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x90);
inline constexpr auto kProximitySourceArrayDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x98);
inline constexpr auto kProximitySourceEntryDispatch = NFS_COPY_LOCATION(rdata_00899200, 0xe4);
inline constexpr auto kAudioEventClientDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x120);
inline constexpr auto kGearboxSoundDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x154);
inline constexpr auto kTurboSoundDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x188);
inline constexpr auto kSparkChatterDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x1bc);
inline constexpr auto kRoadNoiseDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x1f0);
inline constexpr auto kWindNoiseDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x224);
inline constexpr auto kWindWeatherDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x25c);
inline constexpr auto kSkidSoundDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x294);
inline constexpr auto kTrafficSkidSoundDispatch = NFS_COPY_LOCATION(rdata_00899200, 0x2c8);

}  // namespace nfs::audio
