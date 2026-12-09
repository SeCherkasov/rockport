#include "game/world/scenery/scenery_group_registry.h"
#include "game/world/roads/road_network.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// GRaceBin, zGameplay.obj.

namespace nfs::race {
// 0x005DD140, 27 bytes. Byte-for-byte copy of 0x005DBF00 for another
// class. Cdecl, `jmp`.
void DisableBarriers_5dd140() {
    ::nfs::world::SceneryGroupRegistry::ResetBarriersAndGroups();
    world::RoadNetwork::ResetBarriers();
    world::RoadNetwork::ResetRaceSegments();
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dd140, nfs::race::DisableBarriers_5dd140);
NFS_DIAGNOSTIC_CODE(0x005dd140, nfs::race::DisableBarriers_5dd140);
