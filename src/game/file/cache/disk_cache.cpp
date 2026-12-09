#include "game/file/filesystem/platform_settings.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/runtime/record_search.h"
#include "game/string/locale/text.h"
#include "game/thread/system_mutex.h"
#include "game/file/checksums.h"
#include "game/file/whole_file.h"
#include "game/file/file_allocator.h"
#include "game/file/filesystem/device_files.h"
#include "game/file/cache/disk_cache.h"
#include "game/file/cache/prefetch_worker.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
int CompareNames_7ef0ef(const void* left, const void* right);
}
namespace nfs::sweep15 {
}
namespace nfs::sweep53 {
}
namespace nfs::file {
namespace {
using AllocationNote = FileAllocationNote;
}
DiskCacheHeader* DiskFileCache::Current() {
    return PrefetchWorker::Current().cache;
}
long long DiskFileCache::FreeSpace(const char* path) {
    // Both the physical driver and cache consumers use the full EDX:EAX result.
    return static_cast<long long>(DeviceFiles::AvailableBytes(path));
}
int DiskFileCache::CompareNames(const char* left, const char* right) {
    return ::nfs::str::LocaleText::CompareIgnoringCase(left, right);
}
DiskCacheEntry* DiskFileCache::Find(const char* name, DiskCacheHeader* header) {
    // Keep the registered comparator's identity for the existing search provider.
    return static_cast<DiskCacheEntry*>(::nfs::runtime::SortedRecordSearch::Find(
        name, header->Entries(), header->entryCount, sizeof(DiskCacheEntry),
        &CompareNames_7ef0ef));
}
unsigned char DiskFileCache::Contains(const char* name) {
    if (PrefetchWorker::Current().cacheEnabled == 0) return 0;
    const char first = name[0];
    if (first == '\\' || first == '/' || name[1] == ':') return 0;
    DiskCacheHeader* const header = Current();
    if (header == nullptr) return 0;
    if (first == '.') name += 2;
    DiskCacheEntry* const entry = Find(name, header);
    return entry != nullptr ? entry->held : 0;
}
DiskCacheEntry* DiskFileCache::Insert(const char* name) {
    auto* const lock = &PrefetchWorker::Current().lock;
    ::nfs::thread::SystemMutex::Lock(lock);
    DiskCacheHeader* const previous = Current();
    unsigned count = 1;
    if (previous != nullptr) count = previous->entryCount + 1u;
    // The original allocation reserves an additional 0x108 bytes after rows.
    const unsigned size = count * sizeof(DiskCacheEntry) + 0x230u;
    const AllocationNote label{1, NFS_AT(rdata_008C20DC), nullptr};
    const AllocationNote sourceFile{5, NFS_AT(rdata_008C20E8), &label};
    const AllocationNote line{6, 0x4d5u, &sourceFile};
    auto* fresh = static_cast<DiskCacheHeader*>(FileAllocator::Allocate(size, &line));
    PrefetchWorker::Current().cache = fresh;
    ::nfs::memory::PlatformBlockTransfers::Clear(fresh, size);
    fresh = Current();
    fresh->entryCount = count;
    if (previous != nullptr) {
        fresh->totalLow = previous->totalLow;
        fresh->totalHigh = previous->totalHigh;
    }
    int index = 0;
    const char* source = reinterpret_cast<const char*>(
        reinterpret_cast<unsigned>(previous) + sizeof(DiskCacheHeader));
    DiskCacheEntry* target = fresh->Entries();
    DiskCacheHeader* table = fresh;
    if (static_cast<int>(table->entryCount - 1u) > 0) {
        for (;;) {
            if (CompareNames(name, source) <= 0) {
                table = Current();
                break;
            }
            ::nfs::memory::PlatformBlockTransfers::Copy(target, source, sizeof(DiskCacheEntry));
            source += sizeof(DiskCacheEntry);
            table = Current();
            ++target;
            ++index;
            if (index >= static_cast<int>(table->entryCount - 1u)) break;
        }
    }
    ::nfs::CopyText(target->name, name);
    target->held = 0;
    const unsigned rest = (table->entryCount - static_cast<unsigned>(index) - 1u) *
                          sizeof(DiskCacheEntry);
    ::nfs::memory::PlatformBlockTransfers::Copy(target + 1, source, rest);
    if (previous != nullptr) {
        FileAllocator::Release(previous);
    }
    ::nfs::thread::SystemMutex::Unlock(lock);
    PrefetchWorker::Current().cacheDirty = 1;
    return target;
}
void DiskFileCache::Flush() {
    if (PrefetchWorker::Current().cacheDirty != 1u) return;
    DiskCacheHeader* const cache = Current();
    unsigned bytes = cache->entryCount * sizeof(DiskCacheEntry);
    cache->headerSize = sizeof(DiskCacheHeader);
    cache->version = 1;
    const int checksum = FileChecksums::Directory(
        cache->Entries(), static_cast<int>(bytes));
    DiskCacheHeader* const writtenCache = Current();
    writtenCache->checksum = checksum;
    char path[0x104];
    ::nfs::CopyText(path, FileSettings().cacheDirectory);
    const char* const tail = *OpaqueAt<const char*>(NFS_AT(data_00907734));
    const unsigned tailSize = ::nfs::TextLength(tail) + 1u;
    char* const end = path + ::nfs::TextLength(path);
    ::nfs::CopyWords(end, tail, tailSize >> 2);
    for (unsigned i = tailSize & ~3u; i < tailSize; ++i) end[i] = tail[i];
    bytes += sizeof(DiskCacheHeader);
    WholeFile::WriteOnDevice(path, writtenCache, bytes, 1);
    PrefetchWorker::Current().cacheDirty = 0;
}
}  // namespace nfs::file
