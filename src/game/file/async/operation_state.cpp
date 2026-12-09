#include "game/file/async/operation.h"
#include "game/file/original_data/objects.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {

void NFS_THISCALL FileOperation::RestoreBaseTable(FileOperation* operation) {
    operation->vtable = NFS_AT(rdata_008C1FA4);
}

int NFS_THISCALL FileOperation::FinishedState(const FileOperation* operation) {
    return operation->finished;
}

void NFS_THISCALL FileOperation::ClearHandle(FileOperation* operation) {
    operation->handle = 0;
}

unsigned NFS_THISCALL FileOperation::ReadPriority(const FileOperation* operation) {
    return operation->priority;
}

unsigned NFS_THISCALL FileOperation::HasFailed(const FileOperation* operation) {
    return operation->failed == 1 ? 1u : 0u;
}

void NFS_THISCALL FileOperation::SetPriority(FileOperation* operation, unsigned value) {
    operation->priority = static_cast<unsigned char>(value);
}

void NFS_THISCALL FileOperation::Finish(FileOperation* operation,
    [[maybe_unused]] unsigned unused) {
    operation->finished = 1;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007ecf86, nfs::file::FileOperation::RestoreBaseTable);
NFS_DIAGNOSTIC_CODE(0x007ecf86, nfs::file::FileOperation::RestoreBaseTable);
NFS_BIND_CODE(0x007ecf96, nfs::file::FileOperation::FinishedState);
NFS_DIAGNOSTIC_CODE(0x007ecf96, nfs::file::FileOperation::FinishedState);
NFS_BIND_CODE(0x007ecfad, nfs::file::FileOperation::ClearHandle);
NFS_DIAGNOSTIC_CODE(0x007ecfad, nfs::file::FileOperation::ClearHandle);
NFS_BIND_CODE(0x007ecf91, nfs::file::FileOperation::ReadPriority);
NFS_DIAGNOSTIC_CODE(0x007ecf91, nfs::file::FileOperation::ReadPriority);
NFS_BIND_CODE(0x007ecf9f, nfs::file::FileOperation::HasFailed);
NFS_DIAGNOSTIC_CODE(0x007ecf9f, nfs::file::FileOperation::HasFailed);
NFS_BIND_CODE(0x007ecfb2, nfs::file::FileOperation::SetPriority);
NFS_DIAGNOSTIC_CODE(0x007ecfb2, nfs::file::FileOperation::SetPriority);
NFS_BIND_CODE(0x007ee8d8, nfs::file::FileOperation::Finish);
NFS_DIAGNOSTIC_CODE(0x007ee8d8, nfs::file::FileOperation::Finish);
