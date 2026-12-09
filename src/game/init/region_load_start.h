#pragma once

#include "core/original.h"
#include "game/world/streaming/regionloader.h"

namespace nfs::game {
struct FlowMemorySnapshot;
}

namespace nfs::init {

// Startup behavior for an existing, partially known RegionLoader. This
// service does not construct the loader or establish its allocation size.
class RegionLoadStart {
public:
    static void NFS_THISCALL Start(world::RegionLoader* loader);
    static void GlobalCallback();

private:
    struct EventStorage;
    static void StartStages(world::RegionLoader* loader);
    static void QueueMemoryImage(game::FlowMemorySnapshot* snapshot);
    static bool SelectSinglePlayerPool();
    static void ConfigureCarPool();
    static void ConstructLoadingEvent(void* state);
    static void ReleaseLoadingEvent(void* state);
    static void PublishLoadingEvent();
};

}  // namespace nfs::init
