#include "game/sim/activity_interface.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/hook.h"

namespace nfs::sim {
void* NFS_THISCALL ConstructActivityInterface(void* storage, void* registry) {
    return ActivityInterface::Initialize(storage, registry);
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006f6c40, nfs::sim::ConstructActivityInterface);
NFS_DIAGNOSTIC_CODE(0x006f6c40, nfs::sim::ConstructActivityInterface);
NFS_BIND_CODE(0x006f6bc0, nfs::sim::ActivityInterface::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x006f6bc0, nfs::sim::ActivityInterface::ReleaseStorage);

NFS_BIND_CODE(0x006f6ca0,
    nfs::memory::DeleteOwnedStorage<0x006f6ca0, &nfs::sim::ActivityInterface::ReleaseStorage>);
NFS_DIAGNOSTIC_CODE(0x006f6ca0,
    nfs::memory::DeleteOwnedStorage<0x006f6ca0, &nfs::sim::ActivityInterface::ReleaseStorage>);
