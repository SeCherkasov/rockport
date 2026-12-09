#include "game/string/byte_string.h"
#include "game/file/filesystem/device_files.h"
#include "core/fill.h"
#include "game/file/async/file_requests.h"
#include "game/file/async/concrete_operations.h"
#include "game/file/filesystem/system.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::file {
unsigned FileRequests::Close(FileHandleRecord* file, unsigned priority, unsigned user) {
    FileOperation* const block = FileSystem::AcquireOperation();
    const unsigned built = block ? reinterpret_cast<unsigned>(FileHandleOperation::ConstructClose(
        block, file, priority, user,
        file->device)) : 0;
    return *reinterpret_cast<unsigned*>(Opaque(built) + 0xc);
}
unsigned FileRequests::Read(FileHandleRecord* file, unsigned position, void* buffer, unsigned bytes, unsigned priority, unsigned user) {
    FileOperation* const block = FileSystem::AcquireOperation();
    const unsigned built = block ? reinterpret_cast<unsigned>(FileTransferOperation::ConstructRead(
        block, file, static_cast<int>(bytes), static_cast<int>(position),
        buffer, priority, user, file->device)) : 0;
    return *reinterpret_cast<unsigned*>(Opaque(built) + 0xc);
}
unsigned FileRequests::Read64(FileHandleRecord* file, unsigned positionLow, unsigned positionHigh, void* buffer, unsigned countLow, unsigned countHigh, unsigned priority, unsigned user) {
    FileOperation* const block = FileSystem::AcquireOperation();
    const unsigned built = block ? reinterpret_cast<unsigned>(FileTransferOperation::ConstructRead64(
        block, file, countLow, countHigh, positionLow, positionHigh,
        buffer, priority, user, file->device)) : 0;
    return *reinterpret_cast<unsigned*>(Opaque(built) + 0xc);
}
unsigned FileRequests::Write(FileHandleRecord* file, unsigned position, void* buffer, unsigned bytes, unsigned priority, unsigned user) {
    FileOperation* const block = FileSystem::AcquireOperation();
    const unsigned built = block ? reinterpret_cast<unsigned>(FileTransferOperation::ConstructWrite(
        block, file, static_cast<int>(bytes), static_cast<int>(position),
        buffer, priority, user, file->device)) : 0;
    return *reinterpret_cast<unsigned*>(Opaque(built) + 0xc);
}
unsigned FileRequests::Size(FileHandleRecord* file, unsigned priority, unsigned user) {
    FileOperation* const block = FileSystem::AcquireOperation();
    const unsigned built = block ? reinterpret_cast<unsigned>(FileHandleOperation::ConstructSize(
        block, file, priority, user,
        file->device)) : 0;
    return *reinterpret_cast<unsigned*>(Opaque(built) + 0xc);
}
}  // namespace nfs::file
namespace nfs::file {
unsigned FileRequests::Open(const char* name, unsigned mode, unsigned priority, unsigned user) {
    FileOperation* const block = FileSystem::AcquireOperation();
    unsigned built = 0;
    if (block != nullptr) {
        FileDeviceWorker* const device = DeviceFiles::DeviceForPath(name);
        built = reinterpret_cast<unsigned>(NamedFileOperation::ConstructOpen(
            block, name, mode, priority, user, device));
    }
    return *reinterpret_cast<unsigned*>(Opaque(built) + 0xc);
}
unsigned FileRequests::Exists(const char* name, unsigned priority, unsigned user) {
    FileOperation* const block = FileSystem::AcquireOperation();
    unsigned built = 0;
    if (block != nullptr) {
        FileDeviceWorker* const device = DeviceFiles::DeviceForPath(name);
        built = reinterpret_cast<unsigned>(NamedFileOperation::ConstructExists(
            block, name, priority, user, device));
    }
    return *reinterpret_cast<unsigned*>(Opaque(built) + 0xc);
}
unsigned FileRequests::Remove(const char* path, unsigned priority, unsigned user) {
    char buffer[0x104];
    FileDeviceWorker* device;
    if (::nfs::str::bytes::Find(path, ':') == nullptr) {
        device = DeviceFiles::DeviceForPath(*FileSystem::Current()->searchPaths);
        void* const driver = device->driver;
        using Prefix = const char* NFS_THISCALL(void*);
        const char* const prefix = (*static_cast<Prefix***>(driver))[0x30 / 4](driver);
        CopyText(buffer, prefix);
        const unsigned bytes = TextLength(path) + 1;
        char* const end = buffer + TextLength(buffer);
        CopyBlock(end, path, bytes);
        path = buffer;
    } else {
        device = DeviceFiles::DeviceForPath(path);
    }
    FileOperation* block = FileSystem::AcquireOperation();
    if (block != nullptr) {
        block = &NamedFileOperation::ConstructRemove(block, path, priority, user, device)->operation;
    } else {
        block = Opaque(block);
    }
    return block->handle;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007edb59, nfs::file::FileRequests::Close);
NFS_DIAGNOSTIC_CODE(0x007edb59, nfs::file::FileRequests::Close);
NFS_BIND_CODE(0x007edb85, nfs::file::FileRequests::Read);
NFS_DIAGNOSTIC_CODE(0x007edb85, nfs::file::FileRequests::Read);
NFS_BIND_CODE(0x007edbba, nfs::file::FileRequests::Read64);
NFS_DIAGNOSTIC_CODE(0x007edbba, nfs::file::FileRequests::Read64);
NFS_BIND_CODE(0x007edbf5, nfs::file::FileRequests::Write);
NFS_DIAGNOSTIC_CODE(0x007edbf5, nfs::file::FileRequests::Write);
NFS_BIND_CODE(0x007edc2a, nfs::file::FileRequests::Size);
NFS_DIAGNOSTIC_CODE(0x007edc2a, nfs::file::FileRequests::Size);
NFS_BIND_CODE(0x007ee03a, nfs::file::FileRequests::Open);
NFS_DIAGNOSTIC_CODE(0x007ee03a, nfs::file::FileRequests::Open);
NFS_BIND_CODE(0x007edf53, nfs::file::FileRequests::Exists);
NFS_DIAGNOSTIC_CODE(0x007edf53, nfs::file::FileRequests::Exists);
NFS_BIND_CODE(0x007edf89, nfs::file::FileRequests::Remove);
NFS_DIAGNOSTIC_CODE(0x007edf89, nfs::file::FileRequests::Remove);
