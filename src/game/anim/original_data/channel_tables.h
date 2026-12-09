#pragma once

#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim::channel_tables {

inline constexpr auto kChannelBase = NFS_COPY_LOCATION(rdata_00895528);
inline constexpr auto kChannelBank = NFS_COPY_LOCATION(rdata_00895528, 0x40);

}  // namespace nfs::anim::channel_tables
