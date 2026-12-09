#pragma once

#include "core/original_data/location.h"
#include "game/render/original_data/objects.h"

namespace nfs::render::video_registry {

inline constexpr auto kVisualTreatment = NFS_COPY_LOCATION(rdata_008AEA30);
inline constexpr auto kShadowDetail = NFS_COPY_LOCATION(rdata_008AEA44);
inline constexpr auto kPerformanceLevel = NFS_COPY_LOCATION(rdata_008AEA60);
inline constexpr auto kRacingResolution = NFS_COPY_LOCATION(rdata_008AEA74);
inline constexpr auto kTextureFiltering = NFS_COPY_LOCATION(rdata_008AEA88);
inline constexpr auto kRainEnabled = NFS_COPY_LOCATION(rdata_008AEA9C);
inline constexpr auto kAntiAliasing = NFS_COPY_LOCATION(rdata_008AEAAC);
inline constexpr auto kOverBrightEnabled = NFS_COPY_LOCATION(rdata_008AEAB8);
inline constexpr auto kCarLodLevel = NFS_COPY_LOCATION(rdata_008AEACC);
inline constexpr auto kWorldLodLevel = NFS_COPY_LOCATION(rdata_008AEADC);
inline constexpr auto kParticleSystemEnabled = NFS_COPY_LOCATION(rdata_008AEAEC);
inline constexpr auto kMotionBlurEnabled = NFS_COPY_LOCATION(rdata_008AEB04);
inline constexpr auto kRoadReflectionEnabled = NFS_COPY_LOCATION(rdata_008AEB18);
inline constexpr auto kCarEnvironmentMapUpdateData = NFS_COPY_LOCATION(rdata_008AEB30);
inline constexpr auto kCarEnvironmentMapEnabled = NFS_COPY_LOCATION(rdata_008AEB50);

}  // namespace nfs::render::video_registry
