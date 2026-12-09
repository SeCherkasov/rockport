#pragma once

#include "game/init/track_loader.h"
#include "game/world/streaming/regionloader.h"

namespace nfs::init {

// The global track record keeps its opaque tail; methods use only the prefix.
struct TrackLoaderStorage {
    TrackLoader loader;
    unsigned char unknown08[0x14];
    unsigned unknown1C[2];
};

static_assert(sizeof(world::RegionLoader) == 0x18);
static_assert(sizeof(TrackLoader) == 8);
static_assert(offsetof(TrackLoaderStorage, loader) == 0);
static_assert(offsetof(TrackLoaderStorage, unknown08) == 0x08);
static_assert(offsetof(TrackLoaderStorage, unknown1C) == 0x1c);
static_assert(sizeof(TrackLoaderStorage) == 0x24);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern world::RegionLoader initRegionLoader __asm__("initRegionLoader");
extern TrackLoaderStorage initTrackLoaderStorage __asm__("initTrackLoaderStorage");
inline constexpr auto kRegionLoaderOperand = &initRegionLoader;
inline constexpr auto kTrackLoaderOperand = &initTrackLoaderStorage.loader;
#else
inline constexpr unsigned kRegionLoaderOperand = 0x008f8334u;
inline constexpr unsigned kTrackLoaderOperand = 0x008f834cu;
#endif

inline world::RegionLoader& CurrentRegionLoader() {
    return *reinterpret_cast<world::RegionLoader*>(kRegionLoaderOperand);
}

inline TrackLoader& CurrentTrackLoader() {
    return *reinterpret_cast<TrackLoader*>(kTrackLoaderOperand);
}

}  // namespace nfs::init
