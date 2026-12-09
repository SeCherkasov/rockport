#pragma once

#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera::action_resources {

inline constexpr auto kDriveActionName = NFS_COPY_LOCATION(rdata_00894C1C, 0x4);
inline constexpr auto kIceActionName = NFS_COPY_LOCATION(rdata_00894CBC);
inline constexpr auto kTrackCarActionName = NFS_COPY_LOCATION(rdata_00894FE8);
inline constexpr auto kMessagePortName = NFS_COPY_LOCATION(rdata_00895310);

}  // namespace nfs::camera::action_resources
