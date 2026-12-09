#include "game/frontend/storage/frontend_heap.h"
#include "core/hook.h"

NFS_BIND_CODE(0x005b0d70, nfs::frontend::FrontEndHeap::Open);
NFS_DIAGNOSTIC_CODE(0x005b0d70, nfs::frontend::FrontEndHeap::Open);
NFS_BIND_CODE(0x005b0de0, nfs::frontend::FrontEndHeap::Release);
NFS_DIAGNOSTIC_CODE(0x005b0de0, nfs::frontend::FrontEndHeap::Release);
