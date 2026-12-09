#include "game/thread/runtime_locks.h"
#include "platform/imports.h"
#include "game/string/byte_string.h"
#include "game/file/filesystem/path_service.h"
#include "game/runtime/thread_errors.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/files.h"
#include "platform/runtime_cleanup.h"


namespace nfs::file {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}

namespace {
constexpr int kDirectoryLock = 7;
constexpr unsigned kPathCapacity = 0x104;
void UnlockDirectory(void*) { ::nfs::thread::ThreadRuntimeLocks::Unlock(kDirectoryLock); }
struct DirectoryQuery { int drive; char* output; int room; char* result; };
void QueryDirectory(void* payload) {
    auto& query = *static_cast<DirectoryQuery*>(payload);
    query.result = PathService::DriveDirectoryUnlocked(query.drive, query.output, query.room);
}
struct DriveChange { int drive; int result; };
void SetDrive(void* payload) {
    auto& change = *static_cast<DriveChange*>(payload);
    const char path[]{static_cast<char>(change.drive + 0x40), ':', '\0'};
    using ChangeDirectory = int NFS_STDCALL(const char*);
    if (Global<ChangeDirectory*>(NFS_IMPORT_AT(SetCurrentDirectoryA))(path) != 0) {
        change.result = 0;
    } else {
        runtime::ThreadErrors::RecordSystemError(platform::files::LastError());
        change.result = -1;
    }
}
}

// 0x00860620: a drive number uses the game's 1=A convention, including
// the byte conversion for values outside the ordinary drive range.
int PathService::HasDrive(int drive) {
    if (drive == 0) return 1;
    const char root[]{static_cast<char>(static_cast<unsigned>(drive) + 0x40u), ':', '\\', '\0'};
    const unsigned type = platform::files::DriveType(root);
    return type != 0 && type != 1;
}

// 0x0085E3C0: lock 7 covers the directory change and error publication.
int PathService::ChangeDrive(int drive) {
    if (drive < 1 || drive > 0x1f) {
        runtime::ThreadErrors::Number() = 0xd;
        runtime::ThreadErrors::SystemCode() = 0xf;
        return -1;
    }
    DriveChange change{drive, -1};
    ::nfs::thread::ThreadRuntimeLocks::Lock(kDirectoryLock);
    platform::RunWithRuntimeCleanup(SetDrive, UnlockDirectory, &change);
    return change.result;
}

// 0x008603C0 / 0x00860440: the cleanup replaces the old lock-7 finally
// on both ordinary return and the native runtime unwind path.
char* PathService::CurrentDirectory(char* output, int room) {
    return DriveDirectory(0, output, room);
}
char* PathService::DriveDirectory(int drive, char* output, int room) {
    DirectoryQuery query{drive, output, room, nullptr};
    ::nfs::thread::ThreadRuntimeLocks::Lock(kDirectoryLock);
    platform::RunWithRuntimeCleanup(QueryDirectory, UnlockDirectory, &query);
    return query.result;
}

// 0x008604C0. Keep the unsigned length increment, signed room comparison,
// and allocation bound. Host failures here do not translate last-error.
char* PathService::DriveDirectoryUnlocked(int drive, char* output, int room) {
    char path[kPathCapacity];
    unsigned length;
    if (drive == 0) {
        length = platform::files::WorkingDirectory(kPathCapacity, path);
    } else {
        if (!HasDrive(drive)) {
            runtime::ThreadErrors::SystemCode() = 0xf;
            runtime::ThreadErrors::Number() = 0xd;
            return nullptr;
        }
        const char request[]{static_cast<char>(static_cast<unsigned>(drive) + 0x40u), ':', '.', '\0'};
        char* filename;
        using FullPath = unsigned NFS_STDCALL(const char*, unsigned, char*, char**);
        length = Global<FullPath*>(NFS_IMPORT_AT(GetFullPathNameA))(
            request, kPathCapacity, path, &filename);
    }
    if (length == 0 || ++length > kPathCapacity) return nullptr;
    char* target = output;
    if (target == nullptr) {
        const int capacity = static_cast<int>(length) > room ? static_cast<int>(length) : room;
        target = static_cast<char*>(memory::runtime::Allocate(static_cast<unsigned>(capacity)));
        if (target == nullptr) {
            runtime::ThreadErrors::Number() = 0xc;
            return nullptr;
        }
    } else if (static_cast<int>(length) > room) {
        runtime::ThreadErrors::Number() = 0x22;
        return nullptr;
    }
    return ::nfs::str::bytes::Copy(target, path);
}

// 0x0085E490. The implicit allocation is always 0x104 bytes; explicit
// buffers retain the caller's unsigned bound and the original error order.
char* PathService::Resolve(char* output, const char* path, unsigned room) {
    if (path == nullptr || *path == '\0') {
        return CurrentDirectory(output, static_cast<int>(room));
    }
    char* target;
    if (output == nullptr) {
        target = static_cast<char*>(memory::runtime::Allocate(0x104));
        if (target == nullptr) {
            runtime::ThreadErrors::Number() = 0xc;
            return nullptr;
        }
        room = 0x104;
    } else {
        target = output;
    }
    using FullPath = unsigned NFS_STDCALL(const char*, unsigned, char*, char**);
    char* name;
    const unsigned length = Global<FullPath*>(NFS_IMPORT_AT(GetFullPathNameA))(
        path, room, target, &name);
    if (length >= room) {
        if (output == nullptr) memory::runtime::Release(target);
        runtime::ThreadErrors::Number() = 0x22;
        return nullptr;
    }
    if (length == 0) {
        if (output == nullptr) memory::runtime::Release(target);
        runtime::ThreadErrors::RecordSystemError(platform::files::LastError());
        return nullptr;
    }
    return target;
}
}

NFS_BIND_CODE(0x0085e490, nfs::file::PathService::Resolve);
NFS_DIAGNOSTIC_CODE(0x0085e490, nfs::file::PathService::Resolve);
NFS_BIND_CODE(0x00860620, nfs::file::PathService::HasDrive);
NFS_DIAGNOSTIC_CODE(0x00860620, nfs::file::PathService::HasDrive);
NFS_BIND_CODE(0x0085e3c0, nfs::file::PathService::ChangeDrive);
NFS_DIAGNOSTIC_CODE(0x0085e3c0, nfs::file::PathService::ChangeDrive);
NFS_BIND_CODE(0x008603c0, nfs::file::PathService::CurrentDirectory);
NFS_DIAGNOSTIC_CODE(0x008603c0, nfs::file::PathService::CurrentDirectory);
NFS_BIND_CODE(0x00860440, nfs::file::PathService::DriveDirectory);
NFS_DIAGNOSTIC_CODE(0x00860440, nfs::file::PathService::DriveDirectory);
NFS_BIND_CODE(0x008604c0, nfs::file::PathService::DriveDirectoryUnlocked);
NFS_DIAGNOSTIC_CODE(0x008604c0, nfs::file::PathService::DriveDirectoryUnlocked);
