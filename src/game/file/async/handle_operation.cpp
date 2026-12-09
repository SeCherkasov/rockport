#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/file/async/concrete_operations.h"
#include "game/file/filesystem/system.h"
#include "game/file/filesystem/device_files.h"

namespace nfs::file {
FileHandleOperation* FileHandleOperation::Construct(void* storage, FileHandleRecord* file,
    unsigned table, unsigned priority, unsigned user, FileDeviceWorker* device) {
    auto* const self = static_cast<FileHandleOperation*>(storage);
    FileOperation::Construct(storage, static_cast<unsigned char>(priority), user, device);
    self->operation.vtable = table;
    self->operation.file = file;
    self->operation.Enqueue();
    return self;
}
FileHandleOperation* NFS_THISCALL FileHandleOperation::ConstructClose(void* storage,
    FileHandleRecord* file, unsigned priority, unsigned user, FileDeviceWorker* device) {
    return Construct(storage, file, ConcreteOperationTable(ConcreteOperation::Close), priority, user, device);
}
FileHandleOperation* NFS_THISCALL FileHandleOperation::ConstructSize(void* storage,
    FileHandleRecord* file, unsigned priority, unsigned user, FileDeviceWorker* device) {
    return Construct(storage, file, ConcreteOperationTable(ConcreteOperation::Size), priority, user, device);
}
unsigned NFS_THISCALL FileHandleOperation::ReadSize(FileHandleOperation* self, FileDeviceWorker*) {
    auto& operation = self->operation;
    const FileHandleRecord* const file = operation.file;
    operation.offsetLow = file->sizeLow;
    const unsigned sizeHigh = file->sizeHigh;
    operation.offsetHigh = sizeHigh;
    operation.finished = 1;
    return sizeHigh;
}
unsigned long long NFS_THISCALL FileHandleOperation::Size(const FileHandleOperation* self) {
    const auto& operation = self->operation;
    return operation.offsetLow | (static_cast<unsigned long long>(operation.offsetHigh) << 32);
}
unsigned long long NFS_THISCALL FileHandleOperation::Close(FileHandleOperation* self) {
    DeviceFiles::Close(self->operation.file);
    return 1;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007ee8aa, nfs::file::FileHandleOperation::ConstructClose);
NFS_DIAGNOSTIC_CODE(0x007ee8aa, nfs::file::FileHandleOperation::ConstructClose);
NFS_BIND_CODE(0x007eec70, nfs::file::FileHandleOperation::ConstructSize);
NFS_DIAGNOSTIC_CODE(0x007eec70, nfs::file::FileHandleOperation::ConstructSize);
NFS_BIND_CODE(0x007ee8e2, nfs::file::FileHandleOperation::Close);
NFS_DIAGNOSTIC_CODE(0x007ee8e2, nfs::file::FileHandleOperation::Close);
NFS_BIND_CODE(0x007eecb4, nfs::file::FileHandleOperation::Size);
NFS_DIAGNOSTIC_CODE(0x007eecb4, nfs::file::FileHandleOperation::Size);
NFS_BIND_CODE(0x007eec9e, nfs::file::FileHandleOperation::ReadSize);
NFS_DIAGNOSTIC_CODE(0x007eec9e, nfs::file::FileHandleOperation::ReadSize);
