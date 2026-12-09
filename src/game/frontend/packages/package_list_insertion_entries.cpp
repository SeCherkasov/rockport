#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"

NFS_BIND_CODE(0x005b2160, nfs::frontend::PackageList::InsertAfter);
NFS_DIAGNOSTIC_CODE(0x005b2160, nfs::frontend::PackageList::InsertAfter);
NFS_BIND_CODE(0x005b3af0, nfs::frontend::PackageList::PushFront);
NFS_DIAGNOSTIC_CODE(0x005b3af0, nfs::frontend::PackageList::PushFront);
NFS_BIND_CODE(0x005b2210, nfs::frontend::PackageList::ReplaceNodeReference);
NFS_DIAGNOSTIC_CODE(0x005b2210, nfs::frontend::PackageList::ReplaceNodeReference);
NFS_BIND_CODE(0x005b3da0, nfs::frontend::FEPackage::AppendSeparateMessage);
NFS_DIAGNOSTIC_CODE(0x005b3da0, nfs::frontend::FEPackage::AppendSeparateMessage);
