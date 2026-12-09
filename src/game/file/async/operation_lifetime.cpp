#include "game/file/async/operation.h"
#include "game/file/original_data/objects.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {

// The nine deleting destructors share this complete body. The collector's
// Finish callbacks separately own the request's name/handle cleanup.
FileOperation* NFS_THISCALL FileOperation::Destroy(FileOperation* operation,
                                                  unsigned flags) {
    operation->vtable = NFS_AT(rdata_008C1FA4);
    if ((flags & 1u) != 0u) {
        ::nfs::memory::runtime::Release(operation);
    }
    return operation;
}

// Some requests ignore cancellation. The native entries are a bare RET 4;
// no status is produced and no payload or completion observer is touched.
void NFS_THISCALL FileOperation::IgnoreCancellation(FileOperation*, FileDeviceWorker*) {}

} // namespace nfs::file

NFS_BIND_CODE(0x007ecfcc, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007ecfcc, nfs::file::FileOperation::Destroy);
NFS_BIND_CODE(0x007ee758, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007ee758, nfs::file::FileOperation::Destroy);
NFS_BIND_CODE(0x007ee7f5, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007ee7f5, nfs::file::FileOperation::Destroy);
NFS_BIND_CODE(0x007ee88a, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007ee88a, nfs::file::FileOperation::Destroy);
NFS_BIND_CODE(0x007ee8f2, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007ee8f2, nfs::file::FileOperation::Destroy);
NFS_BIND_CODE(0x007ee969, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007ee969, nfs::file::FileOperation::Destroy);
NFS_BIND_CODE(0x007eea9a, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007eea9a, nfs::file::FileOperation::Destroy);
NFS_BIND_CODE(0x007eec50, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007eec50, nfs::file::FileOperation::Destroy);
NFS_BIND_CODE(0x007eecbb, nfs::file::FileOperation::Destroy);
NFS_DIAGNOSTIC_CODE(0x007eecbb, nfs::file::FileOperation::Destroy);
NFS_BIND_ENTRY(0x007ee7f2, nfs::file::FileOperation::IgnoreCancellation);
NFS_BIND_ENTRY(0x007ee8df, nfs::file::FileOperation::IgnoreCancellation);
