#include "game/frontend/scripts/fereflist.h"
#include "core/hook.h"

NFS_BIND_CODE(0x005b2610, nfs::frontend::FERefList::InsertAfter);
NFS_DIAGNOSTIC_CODE(0x005b2610, nfs::frontend::FERefList::InsertAfter);
NFS_BIND_CODE(0x005b3c50, nfs::frontend::FERefList::PushFront);
NFS_DIAGNOSTIC_CODE(0x005b3c50, nfs::frontend::FERefList::PushFront);
NFS_BIND_CODE(0x005b3c80, nfs::frontend::FERefList::PushBack);
NFS_DIAGNOSTIC_CODE(0x005b3c80, nfs::frontend::FERefList::PushBack);
