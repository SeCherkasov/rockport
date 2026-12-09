#include "core/hook.h"
#include "core/original.h"
#include "game/physics/broadphase/sweep_root_storage.h"

namespace nfs::physics {

template <SweepEndpoint* SweepRoots::*Root>
int SortAvoidanceSweepAxis() {
    return CodeAt<int(SweepEndpoint*)>(0x0041c260u)(AvoidanceSweepRoots().*Root);
}

}  // namespace nfs::physics

namespace {

NFS_BIND_CODE(0x00424b00, nfs::physics::SortAvoidanceSweepAxis<&nfs::physics::SweepRoots::xRoot>);
NFS_DIAGNOSTIC_CODE(0x00424b00, nfs::physics::SortAvoidanceSweepAxis<&nfs::physics::SweepRoots::xRoot>);
NFS_BIND_CODE(0x00424b10, nfs::physics::SortAvoidanceSweepAxis<&nfs::physics::SweepRoots::zRoot>);
NFS_DIAGNOSTIC_CODE(0x00424b10, nfs::physics::SortAvoidanceSweepAxis<&nfs::physics::SweepRoots::zRoot>);

}  // namespace
