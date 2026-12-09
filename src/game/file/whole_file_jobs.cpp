#include "game/file/whole_file.h"
#include "game/file/async/file_sync.h"
#include "game/file/filesystem/device_files.h"

namespace nfs::file {
namespace {
int LoadJob(unsigned priority, void* request) {
    return static_cast<int>(reinterpret_cast<unsigned>(WholeFile::Load(
        static_cast<int>(priority), *static_cast<WholeFileRequest*>(request))));
}
int DirectoryJob(unsigned priority, void* request) {
    return static_cast<int>(reinterpret_cast<unsigned>(WholeFile::LoadArchiveDirectory(
        static_cast<int>(priority), *static_cast<ArchiveHeaderRequest*>(request))));
}
int SizeJob(unsigned priority, void* request) {
    return WholeFile::Size(static_cast<int>(priority), static_cast<WholeFileRequest*>(request)->path);
}
int ReadJob(unsigned priority, void* request) {
    return WholeFile::Read(static_cast<int>(priority), *static_cast<WholeFileTransfer*>(request));
}
int WriteJob(unsigned priority, void* request) {
    return WholeFile::Write(static_cast<int>(priority), *static_cast<WholeFileTransfer*>(request));
}
int LoadManyJob(unsigned, void* request) {
    return WholeFile::LoadMany(*static_cast<WholeFileBatch*>(request));
}
int Execute(const char* path, FileDeviceWorker::Job* job, void* request) {
    return DeviceFiles::DeviceForPath(path)->Execute(job, 100, request);
}
}
int WholeFile::Size(int priority, const char* path) {
    auto* const handle = FileSync::Open(path, 1, static_cast<unsigned>(priority));
    if (handle == nullptr) return 0;
    const unsigned rest = static_cast<unsigned>(priority) - 1u;
    const int size = static_cast<int>(FileSync::Size(handle, rest));
    FileSync::Close(handle, rest);
    return size;
}
int WholeFile::SizeOnDevice(const char* path, unsigned mode) {
    WholeFileRequest request;
    request.path = path;
    request.unk_0c = mode;
    return Execute(path, SizeJob, &request);
}
void* WholeFile::LoadOnDevice(const char* path, unsigned* bytes, unsigned flags, unsigned mode) {
    WholeFileRequest request;
    request.path = path;
    request.unk_0c = mode;
    request.flags = flags;
    const int result = Execute(path, LoadJob, &request);
    // A failed worker does not initialize this output word in the old protocol.
    if (bytes != nullptr) *bytes = request.bytes;
    return reinterpret_cast<void*>(static_cast<unsigned>(result));
}
int WholeFile::Read(int priority, const WholeFileTransfer& request) {
    const unsigned bytes = request.bytes;
    auto* const handle = FileSync::Open(request.path, 1, static_cast<unsigned>(priority));
    if (handle == nullptr) return 0;
    const unsigned rest = static_cast<unsigned>(priority) - 1u;
    const int result = FileSync::Read(handle, 0, request.buffer, static_cast<int>(bytes), rest);
    FileSync::Close(handle, rest);
    return result;
}
int WholeFile::ReadOnDevice(const char* path, void* destination, unsigned bytes,
                            unsigned flags, unsigned mode) {
    WholeFileTransfer request{path, destination, bytes, mode, flags};
    return Execute(path, ReadJob, &request);
}
int WholeFile::Write(int priority, const WholeFileTransfer& request) {
    auto* const handle = FileSync::Open(request.path, 6, static_cast<unsigned>(priority));
    if (handle == nullptr) return 0;
    const unsigned rest = static_cast<unsigned>(priority) - 1u;
    const int written = FileSync::Write(handle, 0, request.buffer, request.bytes, rest);
    FileSync::Close(handle, rest);
    // Close may call client code; the expected length is read after it returns.
    return static_cast<unsigned>(written) == request.bytes ? 1 : 0;
}
int WholeFile::WriteOnDevice(const char* path, void* buffer, unsigned bytes, unsigned mode) {
    WholeFileTransfer request;
    request.path = path;
    request.buffer = buffer;
    request.bytes = bytes;
    request.mode = mode;
    return Execute(path, WriteJob, &request) == 1 ? 1 : 0;
}
void* WholeFile::LoadArchiveOnDevice(const char* path, unsigned flags, unsigned mode) {
    ArchiveHeaderRequest request;
    request.path = path;
    request.flags = flags;
    request.mode = mode;
    return reinterpret_cast<void*>(static_cast<unsigned>(Execute(path, DirectoryJob, &request)));
}
int WholeFile::LoadMany(WholeFileBatch& request) {
    int success = 1;
    unsigned bytes = reinterpret_cast<unsigned>(&request);
    for (int index = 0; index < request.count; ++index) {
        const char* const path = request.paths[index];
        const int result = static_cast<int>(reinterpret_cast<unsigned>(
            LoadOnDevice(path, &bytes, request.flags, 0)));
        request.results[index] = result;
        if (request.results[index] == 0) success = 0;
        int* const sizes = request.bytes;
        if (sizes != nullptr) sizes[index] = static_cast<int>(bytes);
    }
    return success;
}
bool WholeFile::LoadManyOnDevice(int count, const char* const* paths, int* results,
                                 int* bytes, unsigned flags, unsigned mode) {
    if (count < 1) return false;
    WholeFileBatch request{count, paths, results, bytes, flags, mode};
    return Execute(*paths, LoadManyJob, &request) == 1;
}
}  // namespace nfs::file
