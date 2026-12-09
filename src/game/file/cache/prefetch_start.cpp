#include "game/file/filesystem/platform_settings.h"
#include "game/string/numbers/integer_parser.h"
#include "game/string/byte_string.h"
#include "game/thread/thread_launcher.h"
#include "game/thread/event.h"
#include "game/thread/system_mutex.h"
#include "game/file/checksums.h"
#include "game/file/whole_file.h"
#include "game/file/file_allocator.h"
#include "game/file/cache/prefetch_worker.h"
#include "platform/files.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <new>

namespace nfs::thread {

}
namespace nfs::sweep53 {
bool FindFirst_7f083a(const char* pattern, void* record);
bool FindNext_7f0895(void* record);
}
namespace nfs::file {
int CloseSearch_7f08e8(void* record);
int FileThread_7ef80a();

namespace {
using AllocationNote = FileAllocationNote;

// This search provider uses a different record from DirectoryEntry.
struct PrefetchSearch {
    unsigned attributes;
    unsigned size;
    void* handle;
    char name[0x104];
};
static_assert(sizeof(PrefetchSearch) == 0x110);
static_assert(offsetof(PrefetchSearch, name) == 0xc);

void Append(char* destination, const char* source) {
    const unsigned bytes = ::nfs::TextLength(source) + 1u;
    ::nfs::CopyBlock(destination + ::nfs::TextLength(destination), source, bytes);
}
void* OpenRead(const char* path) {
    return ::nfs::platform::files::Open(path, 0x80000000u, 0u, nullptr, 3u, 0x80u, nullptr);
}
int ReadPriority(const char* number) {
    return ::nfs::str::numbers::IntegerParser::Decimal32(number);
}
}

PrefetchFile* PrefetchWorker::AllocateFile(unsigned line) {
    const AllocationNote name{1u, NFS_AT(rdata_008C2124), nullptr};
    const AllocationNote source{5u, NFS_AT(rdata_008C20E8), &name};
    const AllocationNote where{6u, line, &source};
    // Default-initialization deliberately leaves next/name/priority untouched.
    return ::new (FileAllocator::Allocate(sizeof(PrefetchFile), &where)) PrefetchFile;
}
void PrefetchWorker::CountCachedFile(PrefetchFile* file, void* handle) {
    DiskCacheEntry* const entry = DiskFileCache::Insert(file->name);
    DiskCacheHeader* const snapshot = cache;
    const unsigned size = ::nfs::platform::files::Size(handle, nullptr);
    const unsigned low = snapshot->totalLow;
    const unsigned sum = low + size;
    snapshot->totalLow = sum;
    snapshot->totalHigh += sum < low ? 1u : 0u;
    entry->held = 1;
    ::nfs::platform::CloseHandle(handle);
}
void PrefetchWorker::LoadCache() {
    char path[0x100];
    ::nfs::CopyText(path, FileSettings().cacheDirectory);
    Append(path, *OpaqueAt<const char*>(NFS_AT(data_00907734)));
    DiskCacheHeader* const loaded = static_cast<DiskCacheHeader*>(WholeFile::LoadOnDevice(path, nullptr, 0, 0));
    cache = loaded;
    if (loaded == nullptr) return;
    DiskCacheHeader* victim = loaded;
    bool keep = false;
    if (loaded->headerSize == 0x128u) {
        const int version = loaded->version;
        if (version >= 1 && version <= 1) {
            // IMUL keeps the low word before the signed length is consumed.
            const int bytes = static_cast<int>(loaded->entryCount * 0x105u);
            const int crc = FileChecksums::Directory(
                loaded->Entries(), bytes);
            victim = cache;
            keep = victim->checksum == crc;
        }
    }
    if (!keep) {
        ReleaseBlock(victim);
        cache = nullptr;
    }
}
void PrefetchWorker::QueueList(const char* list) {
    PrefetchSearch found;
    char directory[0x104];
    char path[0x104];
    PrefetchFile* file = nullptr;
    int count;
    char* const text = reinterpret_cast<char*>(
        WholeFile::LoadOnDevice(list, reinterpret_cast<unsigned*>(&count), 0, 1));
    char* cursor = text;
    if (count > 0) {
        do {
            if (file == nullptr) file = AllocateFile(0x127u);
            char* const number = ::nfs::str::bytes::Find(cursor, ',') + 1;
            char* const comma = ::nfs::str::bytes::Find(number, ',');
            *comma = '\0';
            file->priority = ReadPriority(number);
            char* const end = ::nfs::str::bytes::Find(comma + 1, '\r');
            *end = '\0';
            ::nfs::CopyText(file->name, comma + 1);
            cursor = end + 2;
            if (file->priority <= 1) continue;
            if (::nfs::str::bytes::Find(file->name, '*') == nullptr &&
                ::nfs::str::bytes::Find(file->name, '?') == nullptr) {
                if (DiskFileCache::Contains(file->name) == 1u) continue;
                ::nfs::CopyText(path, FileSettings().cacheDirectory);
                Append(path, file->name);
                void* const handle = OpenRead(path);
                if (handle != reinterpret_cast<void*>(0xffffffffu)) {
                    CountCachedFile(file, handle);
                    continue;
                }
                queued.Insert(file, file->priority);
                file = nullptr;
                continue;
            }

            const int priority = file->priority;
            ::nfs::CopyText(path, FileSettings().sourceDirectory);
            Append(path, file->name);
            ::nfs::CopyText(directory, file->name);
            char* slash = directory + ::nfs::TextLength(directory) - 1;
            // Preserve the original backwards walk, including its unchecked bound.
            do { --slash; } while (*slash != '\\');
            slash[1] = '\0';
            if (!::nfs::sweep53::FindFirst_7f083a(path, &found)) continue;
            do {
                if ((found.attributes & 0x10u) != 0u) continue;
                if (file == nullptr) file = AllocateFile(0x162u);
                ::nfs::CopyText(file->name, directory);
                Append(file->name, found.name);
                if (DiskFileCache::Contains(file->name) != 0u) continue;
                ::nfs::CopyText(path, FileSettings().cacheDirectory);
                Append(path, file->name);
                void* const handle = OpenRead(path);
                if (handle != reinterpret_cast<void*>(0xffffffffu)) {
                    CountCachedFile(file, handle);
                    continue;
                }
                file->priority = priority;
                queued.Insert(file, priority);
                file = nullptr;
            } while (::nfs::sweep53::FindNext_7f0895(&found));
            CloseSearch_7f08e8(&found);
        } while (cursor - text < count);
        if (file != nullptr) ReleaseBlock(file);
    }
    ReleaseBlock(text);
}
void PrefetchWorker::Start(const char* list) {
    pause = 0;
    awake = 0;
    quit = 0;
    unk_1a = 1;
    cacheDirty = 0;
    lock.Initialize();
    ::nfs::thread::Event::Create(event);
    ::nfs::thread::ThreadLauncher::Start(&thread, reinterpret_cast<void*>(&FileThread_7ef80a),
                              nullptr, 0u, 0u, -3);
    cacheEnabled = 1;
    LoadCache();
    QueueList(list);
    Wake();
}
void Initialise_7ef88e(const char* list) { PrefetchWorker::Current().Start(list); }
}  // namespace nfs::file

NFS_BIND_CODE(0x007ef88e, nfs::file::Initialise_7ef88e);
NFS_DIAGNOSTIC_CODE(0x007ef88e, nfs::file::Initialise_7ef88e);
