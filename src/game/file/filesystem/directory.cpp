#include "game/file/filesystem/directory.h"
#include "platform/imports.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/runtime/thread_errors.h"
#include "game/runtime/locale/calendar_composition.h"
#include "game/string/byte_string.h"
#include "platform/files.h"
#include "core/hook.h"
#include "core/original.h"
#include <bit>

namespace nfs::file {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct NativeDirectoryEntry {
    unsigned attributes;
    FileTimestamp created;
    FileTimestamp accessed;
    FileTimestamp modified;
    unsigned sizeHigh;
    unsigned sizeLow;
    unsigned reserved[2];
    char name[260];
    char shortName[14];
    unsigned char padding[2];
};
static_assert(sizeof(NativeDirectoryEntry) == 0x140);
static_assert(offsetof(NativeDirectoryEntry, created) == 4);
static_assert(offsetof(NativeDirectoryEntry, accessed) == 0xc);
static_assert(offsetof(NativeDirectoryEntry, modified) == 0x14);
static_assert(offsetof(NativeDirectoryEntry, sizeLow) == 0x20);
static_assert(offsetof(NativeDirectoryEntry, name) == 0x2c);

void RecordSearchError() {
    const unsigned error = platform::files::LastError();
    int number;
    switch (error) {
        case 2: case 3: case 18: number = 2; break;
        case 8: number = 0xc; break;
        default: number = 0x16; break;
    }
    runtime::ThreadErrors::Number() = number;
}
void PublishEntry(const NativeDirectoryEntry& native, DirectoryEntry* output) {
    output->attributes = native.attributes == 0x80u ? 0u : native.attributes;
    output->created = FileTimestamp::ToLocalSeconds(&native.created);
    output->accessed = FileTimestamp::ToLocalSeconds(&native.accessed);
    output->modified = FileTimestamp::ToLocalSeconds(&native.modified);
    output->size = native.sizeLow;
    str::bytes::Copy(output->name, native.name);
}
}

// 0x0085E0D0: the local timestamp conversion retains the game's timezone
// and daylight-saving rules rather than substituting the host's time_t.
int FileTimestamp::ToLocalSeconds(const FileTimestamp* timestamp) {
    if (timestamp->low == 0 && timestamp->high == 0) return -1;
    using ToLocal = int NFS_STDCALL(const FileTimestamp*, FileTimestamp*);
    using ToSystem = int NFS_STDCALL(const FileTimestamp*, unsigned short*);
    FileTimestamp local;
    unsigned short system[8];
    if (Global<ToLocal*>(NFS_IMPORT_AT(FileTimeToLocalFileTime))(timestamp, &local) == 0 ||
        Global<ToSystem*>(NFS_IMPORT_AT(FileTimeToSystemTime))(&local, system) == 0) return -1;
    return runtime::CalendarComposition::FromLocalDate(system[0], system[1], system[3],
        system[4], system[5], system[6], -1);
}

// 0x0085DE10 / 0x0085DF60. Preserve error policy, publication order, and
// the native cookie guard after the search and conversion have completed.
int DirectorySearch::First(const char* pattern, DirectoryEntry* output) {
    const unsigned cookie = runtime::StackCookie::Capture();
    NativeDirectoryEntry native;
    const int handle = reinterpret_cast<int>(platform::files::FindFirst(pattern, &native));
    if (handle == -1) RecordSearchError();
    else PublishEntry(native, output);
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        cookie, std::bit_cast<unsigned>(handle)));
}
int DirectorySearch::Next(int handle, DirectoryEntry* output) {
    const unsigned cookie = runtime::StackCookie::Capture();
    NativeDirectoryEntry native;
    int result;
    if (platform::files::FindNext(reinterpret_cast<void*>(handle), &native) == 0) {
        RecordSearchError();
        result = -1;
    } else {
        PublishEntry(native, output);
        result = 0;
    }
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        cookie, std::bit_cast<unsigned>(result)));
}
int DirectorySearch::Close(int handle) {
    if (platform::files::CloseSearch(reinterpret_cast<void*>(handle)) != 0) return 0;
    runtime::ThreadErrors::Number() = 0x16;
    return -1;
}

int DirectoryService::Create(const char* path) {
    unsigned error = 0;
    if (platform::files::CreateDirectory(path, nullptr) == 0)
        error = platform::files::LastError();
    if (error == 0) return 0;
    runtime::ThreadErrors::RecordSystemError(error);
    return -1;
}
int DirectoryService::Remove(const char* path) {
    using RemoveDirectory = int NFS_STDCALL(const char*);
    const unsigned error = Global<RemoveDirectory*>(NFS_IMPORT_AT(RemoveDirectoryA))(path) == 0
        ? platform::files::LastError() : 0u;
    if (error == 0) return 0;
    runtime::ThreadErrors::RecordSystemError(error);
    return -1;
}
int DirectoryService::RemoveFile(const char* path) {
    const unsigned error = platform::files::Remove(path) == 0
        ? platform::files::LastError() : 0u;
    if (error == 0) return 0;
    runtime::ThreadErrors::RecordSystemError(error);
    return -1;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0085de10, nfs::file::DirectorySearch::First);
NFS_DIAGNOSTIC_CODE(0x0085de10, nfs::file::DirectorySearch::First);
NFS_BIND_CODE(0x0085df60, nfs::file::DirectorySearch::Next);
NFS_DIAGNOSTIC_CODE(0x0085df60, nfs::file::DirectorySearch::Next);
NFS_BIND_CODE(0x0085e0d0, nfs::file::FileTimestamp::ToLocalSeconds);
NFS_DIAGNOSTIC_CODE(0x0085e0d0, nfs::file::FileTimestamp::ToLocalSeconds);
NFS_BIND_CODE(0x0085e150, nfs::file::DirectoryService::Create);
NFS_DIAGNOSTIC_CODE(0x0085e150, nfs::file::DirectoryService::Create);
NFS_BIND_CODE(0x0085e0a0, nfs::file::DirectorySearch::Close);
NFS_DIAGNOSTIC_CODE(0x0085e0a0, nfs::file::DirectorySearch::Close);
NFS_BIND_CODE(0x0085e6b0, nfs::file::DirectoryService::Remove);
NFS_DIAGNOSTIC_CODE(0x0085e6b0, nfs::file::DirectoryService::Remove);
NFS_BIND_CODE(0x0085e700, nfs::file::DirectoryService::RemoveFile);
NFS_DIAGNOSTIC_CODE(0x0085e700, nfs::file::DirectoryService::RemoveFile);
