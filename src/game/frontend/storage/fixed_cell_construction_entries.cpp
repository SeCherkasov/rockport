#include "game/frontend/storage/fixed_cell_pools.h"
#include "core/hook.h"

NFS_BIND_CODE(0x005c00a0, nfs::frontend::FETrackCellBlock::Build);
NFS_DIAGNOSTIC_CODE(0x005c00a0, nfs::frontend::FETrackCellBlock::Build);
NFS_BIND_CODE(0x005c02b0, nfs::frontend::FEObjectCellBlock::Build);
NFS_DIAGNOSTIC_CODE(0x005c02b0, nfs::frontend::FEObjectCellBlock::Build);
