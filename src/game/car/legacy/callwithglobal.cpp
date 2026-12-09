#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/physics/broadphase/sweep_root_storage.h"

namespace nfs::shape7 {

// One global is handed to one function, and its answer is the answer.
template <auto Global, unsigned Target>
unsigned CallWithGlobal() {
    return CodeAt<unsigned(void*)>(Target)(
        *reinterpret_cast<void**>(Global.Address()));
}

}  // namespace nfs::shape7

namespace {

NFS_BIND_CODE(0x006b0f40, nfs::shape7::CallWithGlobal<NFS_COPY_LOCATION(vehicleSweepRoots, offsetof(nfs::physics::SweepRoots, xRoot)), 0x6a61c0u>);
NFS_DIAGNOSTIC_CODE(0x006b0f40, nfs::shape7::CallWithGlobal<NFS_COPY_LOCATION(vehicleSweepRoots, offsetof(nfs::physics::SweepRoots, xRoot)), 0x6a61c0u>);
NFS_BIND_CODE(0x006b0f50, nfs::shape7::CallWithGlobal<NFS_COPY_LOCATION(vehicleSweepRoots, offsetof(nfs::physics::SweepRoots, zRoot)), 0x6a61c0u>);
NFS_DIAGNOSTIC_CODE(0x006b0f50, nfs::shape7::CallWithGlobal<NFS_COPY_LOCATION(vehicleSweepRoots, offsetof(nfs::physics::SweepRoots, zRoot)), 0x6a61c0u>);

}  // namespace
