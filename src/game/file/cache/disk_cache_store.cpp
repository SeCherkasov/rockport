#include "game/file/filesystem/platform_settings.h"
#include "game/thread/system_mutex.h"
#include "game/file/cache/disk_cache.h"
#include "game/file/filesystem/data_location.h"
#include "game/file/cache/prefetch_worker.h"
#include "platform/files.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/file/original_data/objects.h"

namespace nfs::file {
namespace {
long long WideValue(unsigned low, int high) {
    return static_cast<long long>(
        (static_cast<unsigned long long>(static_cast<unsigned>(high)) << 32) | low);
}
long long AddWide(long long left, long long right) {
    return static_cast<long long>(static_cast<unsigned long long>(left) +
                                  static_cast<unsigned long long>(right));
}
long long SubtractWide(long long left, long long right) {
    return static_cast<long long>(static_cast<unsigned long long>(left) -
                                  static_cast<unsigned long long>(right));
}
void Append(char* text, const char* tail) {
    char* const end = text + ::nfs::TextLength(text);
    ::nfs::CopyBlock(end, tail, ::nfs::TextLength(tail) + 1);
}
}
__attribute__((optimize("no-partial-inlining")))
bool DiskFileCache::Store(const char* name, const void* data, int size,
                          unsigned tag) {
    if (Contains(name) != 0) {
        return true;
    }
    if (data == nullptr) {
        return Copy(name, tag) != 0;
    }
    const long long free = FreeSpace(
        FileSettings().cacheDirectory);
    DiskCacheHeader* state = Current();
    long long cached = 0;
    if (state != nullptr) {
        cached = WideValue(state->totalLow, static_cast<int>(state->totalHigh));
    }
    const long long wide = size;
    if (AddWide(wide, cached) >= WideValue(FileSettings().maximumCacheBytesLow,
                                    FileSettings().maximumCacheBytesHigh)) {
        return false;
    }
    if (SubtractWide(free, wide) > WideValue(FileSettings().minimumFreeBytesLow,
                                 FileSettings().minimumFreeBytesHigh)) {
        return false;
    }

    char target[0x104];
    ::nfs::CopyText(target, FileSettings().cacheDirectory);
    Append(target, name);
    GameDataLocation::CreateParentDirectories(target);
    void* const file = ::nfs::platform::files::Open(
        target, 0x40000000u, 0u, nullptr, 2u, 0x80u, nullptr);
    if (file == reinterpret_cast<void*>(-1)) {
        return false;
    }
    DiskCacheEntry* const entry = Insert(name);
    unsigned written;
    ::nfs::platform::files::Write(file, data, static_cast<unsigned>(size),
                                  &written, nullptr);
    ::nfs::platform::CloseHandle(file);
    if (written != static_cast<unsigned>(size)) {
        ::nfs::platform::files::Remove(target);
        return false;
    }

    bool stored = false;
    auto* const lock = &PrefetchWorker::Current().lock;
    ::nfs::thread::SystemMutex::Lock(lock);
    state = Current();
    const long long total =
        AddWide(WideValue(state->totalLow, static_cast<int>(state->totalHigh)), wide);
    if (total >= WideValue(FileSettings().maximumCacheBytesLow,
                            FileSettings().maximumCacheBytesHigh)) {
        ::nfs::platform::files::Remove(target);
    } else {
        state->totalLow = static_cast<unsigned>(total);
        state->totalHigh = static_cast<unsigned>(total >> 32);
        entry->held = 1;
        stored = true;
    }
    ::nfs::thread::SystemMutex::Unlock(lock);
    return stored;
}

}  // namespace nfs::file
