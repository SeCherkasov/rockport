#include "game/frontend/storage/slot_pool.h"
#include "core/hook.h"

NFS_BIND_CODE(0x005b9070, nfs::frontend::FESlotPool::Allocate);
NFS_DIAGNOSTIC_CODE(0x005b9070, nfs::frontend::FESlotPool::Allocate);
NFS_BIND_CODE(0x005b2ae0, nfs::frontend::FESlotPool::Release);
NFS_DIAGNOSTIC_CODE(0x005b2ae0, nfs::frontend::FESlotPool::Release);
