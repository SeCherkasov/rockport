#include "game/world/collision/world_connections.h"
#include "game/world/effects/world_effect_connection.h"
#include "game/world/vehicles/world_body_connection.h"
#include "core/hook.h"

namespace nfs::world {

void WorldConnections::FetchData(unsigned stepBits) {
    WorldBodyConnection::FetchData(stepBits);
    WorldEffectConnection::FetchData(stepBits);
}

void FetchConnections_779a30(unsigned stepBits) {
    WorldConnections::FetchData(stepBits);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00779a30, nfs::world::FetchConnections_779a30);
NFS_DIAGNOSTIC_CODE(0x00779a30, nfs::world::FetchConnections_779a30);
