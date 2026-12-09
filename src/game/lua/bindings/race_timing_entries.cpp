#include "game/lua/bindings/race_timing.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00604ef0, nfs::lua::RaceTiming::StartAll);
NFS_DIAGNOSTIC_CODE(0x00604ef0, nfs::lua::RaceTiming::StartAll);
NFS_BIND_CODE(0x0060dba0, nfs::lua::RaceTiming::Elapsed);
NFS_DIAGNOSTIC_CODE(0x0060dba0, nfs::lua::RaceTiming::Elapsed);
NFS_BIND_CODE(0x00611510, nfs::lua::RaceTiming::Stop);
NFS_DIAGNOSTIC_CODE(0x00611510, nfs::lua::RaceTiming::Stop);

NFS_BIND_CODE(0x00603f80, nfs::lua::RaceTiming::LapElapsed);
NFS_DIAGNOSTIC_CODE(0x00603f80, nfs::lua::RaceTiming::LapElapsed);

NFS_BIND_CODE(0x00603f90, nfs::lua::RaceTiming::CheckpointElapsed);
NFS_DIAGNOSTIC_CODE(0x00603f90, nfs::lua::RaceTiming::CheckpointElapsed);

NFS_BIND_CODE(0x00605300, nfs::lua::RaceTiming::SetNamedTimer);
NFS_DIAGNOSTIC_CODE(0x00605300, nfs::lua::RaceTiming::SetNamedTimer);

NFS_BIND_CODE(0x00605320, nfs::lua::RaceTiming::KillNamedTimer);
NFS_DIAGNOSTIC_CODE(0x00605320, nfs::lua::RaceTiming::KillNamedTimer);
