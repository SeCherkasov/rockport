#include "game/lua/bindings/race_start_positions.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00604e90, nfs::lua::RaceStartPositions::Capture);
NFS_DIAGNOSTIC_CODE(0x00604e90, nfs::lua::RaceStartPositions::Capture);
NFS_BIND_CODE(0x0060aa50, nfs::lua::RaceStartPositions::Restore);
NFS_DIAGNOSTIC_CODE(0x0060aa50, nfs::lua::RaceStartPositions::Restore);
