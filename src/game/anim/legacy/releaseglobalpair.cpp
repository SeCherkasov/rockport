#include "core/hook.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"

namespace nfs::shape20 {

// A global object is let go, its pointer emptied and a byte beside it cleared.
template <auto Global, auto Flag>
void ReleaseGlobalPair() {
    ::nfs::memory::SlotPoolManager::DestroyCurrent(*reinterpret_cast<void**>(Global.Address()));
    *reinterpret_cast<unsigned*>(Global.Address()) = 0u;
    *reinterpret_cast<unsigned char*>(Flag.Address()) = 0u;
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x004454d0, nfs::shape20::ReleaseGlobalPair<NFS_COPY_LOCATION(data_0090D9B0), NFS_COPY_LOCATION(data_0090D9B4)>);
NFS_DIAGNOSTIC_CODE(0x004454d0, nfs::shape20::ReleaseGlobalPair<NFS_COPY_LOCATION(data_0090D9B0), NFS_COPY_LOCATION(data_0090D9B4)>);
NFS_BIND_CODE(0x00447b20, nfs::shape20::ReleaseGlobalPair<NFS_COPY_LOCATION(data_0090DA80), NFS_COPY_LOCATION(data_0090DA84)>);
NFS_DIAGNOSTIC_CODE(0x00447b20, nfs::shape20::ReleaseGlobalPair<NFS_COPY_LOCATION(data_0090DA80), NFS_COPY_LOCATION(data_0090DA84)>);

}  // namespace
