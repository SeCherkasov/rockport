#include "game/world/scenery/scenery_group_registry.h"
#include "core/hook.h"

// Native NIS completion address shares the scenery registry operation.
NFS_BIND_CODE(0x00659630, nfs::world::SceneryGroupRegistry::EnableDoorGroup);
NFS_DIAGNOSTIC_CODE(0x00659630, nfs::world::SceneryGroupRegistry::EnableDoorGroup);
