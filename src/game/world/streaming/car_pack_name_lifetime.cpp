#include "game/world/streaming/carloader.h"
#include "core/hook.h"
#include "game/string/shared_string_pool.h"

namespace nfs::world {

// Pack names are shared allocations. Releasing a name does not clear the slot:
// the caller has already detached the record and returns it to its current pool.
void NFS_THISCALL CarTexturePack::ReleaseName(CarTexturePack* record) {
    str::SharedStringPool::Current().Release(record->name);
}

void NFS_THISCALL CarSolidPack::ReleaseName(CarSolidPack* record) {
    str::SharedStringPool::Current().Release(record->name);
}

}  // namespace nfs::world

namespace {
NFS_BIND_CODE(0x00748310, nfs::world::CarTexturePack::ReleaseName);
NFS_DIAGNOSTIC_CODE(0x00748310, nfs::world::CarTexturePack::ReleaseName);
NFS_BIND_CODE(0x00748350, nfs::world::CarSolidPack::ReleaseName);
NFS_DIAGNOSTIC_CODE(0x00748350, nfs::world::CarSolidPack::ReleaseName);
}  // namespace
