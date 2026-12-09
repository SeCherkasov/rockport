#include "game/physics/broadphase/sweep_root_storage.h"

#include "core/original_data/copy.h"

namespace nfs::physics {

NFS_COPY_DATA(0x0090D8F0)
constinit SweepRoots NFS_COPY_NAME(avoidanceSweepRoots) = {};
NFS_COPY_ALIAS(data_0090D8F0, avoidanceSweepRoots, 0);
NFS_COPY_ALIAS(data_0090D8F4, avoidanceSweepRoots, 4);

NFS_COPY_BSS(0x009383A0)
constinit SweepRoots NFS_COPY_NAME(vehicleSweepRoots) = {};
NFS_COPY_ALIAS(bss_009383A0, vehicleSweepRoots, 0);
NFS_COPY_ALIAS(bss_009383A4, vehicleSweepRoots, 4);

}  // namespace nfs::physics
