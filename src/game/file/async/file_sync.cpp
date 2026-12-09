#include "game/file/async/file_sync.h"
#include "game/file/async/file_requests.h"
#include "game/file/async/operations.h"
#include "core/hook.h"

namespace nfs::file {
namespace {
unsigned long long Collect(unsigned request) {
    FileOperations::Wait(request);
    return FileOperations::Complete(request);
}
}
FileHandleRecord* FileSync::Open(const char* path, unsigned mode, unsigned priority) {
    return reinterpret_cast<FileHandleRecord*>(static_cast<unsigned>(OpenResult(path, mode, priority)));
}
int FileSync::Read(FileHandleRecord* file, int offset, void* buffer, int bytes, unsigned priority) {
    return static_cast<int>(ReadResult(file, offset, buffer, bytes, priority));
}
int FileSync::Write(FileHandleRecord* file, unsigned offset, const void* buffer, unsigned bytes,
                     unsigned priority) {
    return static_cast<int>(WriteResult(file, offset, buffer, bytes, priority));
}
int FileSync::Close(FileHandleRecord* file, unsigned priority) {
    return static_cast<int>(CloseResult(file, priority));
}
int FileSync::Exists(const char* path, unsigned priority) {
    return static_cast<int>(ExistsResult(path, priority));
}
int FileSync::Remove(const char* path, unsigned priority) {
    return static_cast<int>(RemoveResult(path, priority));
}

unsigned long long FileSync::OpenResult(const char* path, unsigned mode, unsigned priority) {
    return Collect(FileRequests::Open(path, mode, priority, 0));
}
unsigned long long FileSync::ReadResult(FileHandleRecord* file, int offset, void* buffer,
        int bytes, unsigned priority) {
    return Collect(FileRequests::Read64(file, static_cast<unsigned>(offset),
        static_cast<unsigned>(offset >> 31), buffer, static_cast<unsigned>(bytes),
        static_cast<unsigned>(bytes >> 31), priority, 0));
}
unsigned long long FileSync::WriteResult(FileHandleRecord* file, unsigned offset,
        const void* buffer, unsigned bytes, unsigned priority) {
    return Collect(FileRequests::Write(file, offset, const_cast<void*>(buffer), bytes, priority, 0));
}
unsigned long long FileSync::Size(FileHandleRecord* file, unsigned priority) {
    return Collect(FileRequests::Size(file, priority, 0));
}

namespace {
unsigned long long NormalizeLowWord(unsigned long long reply) {
    return (reply & 0xffffffff00000000ull) | (static_cast<unsigned>(reply) != 0u);
}
}
unsigned long long FileSync::CloseResult(FileHandleRecord* file, unsigned priority) {
    return NormalizeLowWord(Collect(FileRequests::Close(file, priority, 0)));
}
unsigned long long FileSync::ExistsResult(const char* path, unsigned priority) {
    return NormalizeLowWord(Collect(FileRequests::Exists(path, priority, 0)));
}
unsigned long long FileSync::ExistsWithDefaultPriority(const char* path) {
    return ExistsResult(path, 0x64);
}
unsigned long long FileSync::RemoveResult(const char* path, unsigned priority) {
    return NormalizeLowWord(Collect(FileRequests::Remove(path, priority, 0)));
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007ece42, nfs::file::FileSync::OpenResult);
NFS_DIAGNOSTIC_CODE(0x007ece42, nfs::file::FileSync::OpenResult);
NFS_BIND_CODE(0x007ece6a, nfs::file::FileSync::ReadResult);
NFS_DIAGNOSTIC_CODE(0x007ece6a, nfs::file::FileSync::ReadResult);
NFS_BIND_CODE(0x007ece9e, nfs::file::FileSync::WriteResult);
NFS_DIAGNOSTIC_CODE(0x007ece9e, nfs::file::FileSync::WriteResult);
NFS_BIND_CODE(0x007ececc, nfs::file::FileSync::CloseResult);
NFS_DIAGNOSTIC_CODE(0x007ececc, nfs::file::FileSync::CloseResult);
NFS_BIND_CODE(0x007ecef7, nfs::file::FileSync::Size);
NFS_DIAGNOSTIC_CODE(0x007ecef7, nfs::file::FileSync::Size);
NFS_BIND_CODE(0x007ecf1c, nfs::file::FileSync::ExistsResult);
NFS_DIAGNOSTIC_CODE(0x007ecf1c, nfs::file::FileSync::ExistsResult);
NFS_BIND_CODE(0x007ecf47, nfs::file::FileSync::RemoveResult);
NFS_DIAGNOSTIC_CODE(0x007ecf47, nfs::file::FileSync::RemoveResult);
NFS_BIND_CODE(0x007f01a4, nfs::file::FileSync::ExistsWithDefaultPriority);
NFS_DIAGNOSTIC_CODE(0x007f01a4, nfs::file::FileSync::ExistsWithDefaultPriority);
