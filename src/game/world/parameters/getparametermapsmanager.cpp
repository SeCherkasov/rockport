#include "game/world/parameters/parameter_map_registry_storage.h"
#include "core/hook.h"

namespace nfs::sweep19 {

// 0x0075E810: lazily initialize the registry of loaded parameter maps.
void* GetParameterMapsManager() {
    return world::EnsureLoadedParameterMaps();
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x0075e810, nfs::sweep19::GetParameterMapsManager);
NFS_DIAGNOSTIC_CODE(0x0075e810, nfs::sweep19::GetParameterMapsManager);
