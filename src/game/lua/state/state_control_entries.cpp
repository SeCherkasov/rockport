#include "game/lua/state/state_control.h"
#include "core/hook.h"

NFS_BIND_CODE(0x006060d0, nfs::lua::StateControl::CollectionThreshold);
NFS_DIAGNOSTIC_CODE(0x006060d0, nfs::lua::StateControl::CollectionThreshold);
NFS_BIND_CODE(0x006060e0, nfs::lua::StateControl::AllocatedKilobytes);
NFS_DIAGNOSTIC_CODE(0x006060e0, nfs::lua::StateControl::AllocatedKilobytes);
NFS_BIND_CODE(0x006060f0, nfs::lua::StateControl::SetCollectionThreshold);
NFS_DIAGNOSTIC_CODE(0x006060f0, nfs::lua::StateControl::SetCollectionThreshold);
NFS_BIND_CODE(0x00607790, nfs::lua::StateControl::Reset);
NFS_DIAGNOSTIC_CODE(0x00607790, nfs::lua::StateControl::Reset);
