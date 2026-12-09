#include "game/world/parameters/parameter_map_registry_storage.h"
#include "core/hook.h"

namespace nfs::world {

void ReleaseAutoParameterAccessors() {
    ParameterMapRegistryState().waitingAccessors.Clear();
}

// 0x007585B0: lazily initialize the list of accessors awaiting a map.
void* GetAutoParameterAccessors_7585b0() {
    return EnsureWaitingParameterAccessors();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007585b0, nfs::world::GetAutoParameterAccessors_7585b0);
NFS_DIAGNOSTIC_CODE(0x007585b0, nfs::world::GetAutoParameterAccessors_7585b0);
NFS_BIND_CODE(0x0088ed80, nfs::world::ReleaseAutoParameterAccessors);
NFS_DIAGNOSTIC_CODE(0x0088ed80, nfs::world::ReleaseAutoParameterAccessors);
