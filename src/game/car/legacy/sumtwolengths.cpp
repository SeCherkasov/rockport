#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/physics/broadphase/sweep_root_storage.h"

namespace nfs::shape25 {

// Two texts measured by the same measure and their lengths added. The order
// matters to the original, so the two calls stay in separate statements.
template <auto First, auto Second, unsigned Measure>
unsigned SumTwoLengths() {
    const unsigned left = CodeAt<unsigned(const void*)>(Measure)(
        *reinterpret_cast<void**>(First.Address()));
    const unsigned right = CodeAt<unsigned(const void*)>(Measure)(
        *reinterpret_cast<void**>(Second.Address()));
    return left + right;
}

}  // namespace nfs::shape25

NFS_BIND_CODE(0x006b4d50,
            nfs::shape25::SumTwoLengths<NFS_COPY_LOCATION(vehicleSweepRoots, offsetof(nfs::physics::SweepRoots, zRoot)), NFS_COPY_LOCATION(vehicleSweepRoots, offsetof(nfs::physics::SweepRoots, xRoot)), 0x6a61c0u>);
NFS_DIAGNOSTIC_CODE(0x006b4d50,
            nfs::shape25::SumTwoLengths<NFS_COPY_LOCATION(vehicleSweepRoots, offsetof(nfs::physics::SweepRoots, zRoot)), NFS_COPY_LOCATION(vehicleSweepRoots, offsetof(nfs::physics::SweepRoots, xRoot)), 0x6a61c0u>);
