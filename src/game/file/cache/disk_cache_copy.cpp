#include "game/file/filesystem/platform_settings.h"
#include "game/thread/system_mutex.h"
#include "game/file/checksums.h"
#include "game/file/async/file_sync.h"
#include "game/file/cache/disk_cache.h"
#include "game/file/filesystem/data_location.h"
#include "platform/threads.h"
#include "game/file/cache/prefetch_worker.h"
#include "platform/files.h"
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
void* const kInvalidFile = reinterpret_cast<void*>(-1);
}
// Copy requires spare space ABOVE the reserve; Store keeps its opposite test.
bool DiskFileCache::Copy(const char* name, unsigned tag) {
    char source[0x104];
    char target[0x104];
    char scratch[0x104];
    unsigned short sum = 0xfbea;
    bool stored = false;

    ::nfs::CopyText(source, FileSettings().sourceDirectory);
    Append(source, name);
    void* const stream =
        FileSync::Open(source, 1u, tag);
    if (stream == nullptr) {
        return false;
    }

    const int size = static_cast<int>(FileSync::Size(static_cast<FileHandleRecord*>(stream), tag));
    const long long free = FreeSpace(
        FileSettings().cacheDirectory);

    DiskCacheHeader* state = Current();
    long long cached = 0;
    if (state != nullptr) {
        cached = WideValue(state->totalLow, static_cast<int>(state->totalHigh));
    }
    const long long total = AddWide(static_cast<long long>(size), cached);
    if (total >= WideValue(FileSettings().maximumCacheBytesLow,
                            FileSettings().maximumCacheBytesHigh)) {
        FileSync::Close(static_cast<FileHandleRecord*>(stream), 0x64u);
        return false;
    }
    const long long spare = SubtractWide(free, static_cast<long long>(size));
    if (spare <= WideValue(FileSettings().minimumFreeBytesLow,
                            FileSettings().minimumFreeBytesHigh)) {
        FileSync::Close(static_cast<FileHandleRecord*>(stream), 0x64u);
        return false;
    }

    ::nfs::CopyText(target, FileSettings().cacheDirectory);
    Append(target, name);
    GameDataLocation::CreateParentDirectories(target);
    ::nfs::CopyText(scratch, FileSettings().cacheDirectory);
    Append(scratch, *OpaqueAt<const char*>(NFS_AT(data_00907738)));

    auto const create = ::nfs::platform::files::CaptureOpen();
    void* file = kInvalidFile;
    bool fresh = true;
    state = Current();
    if (state != nullptr && state->resumeName[0] != '\0') {
        const char* left = &state->resumeName[0];
        const char* right = name;
        bool same;
        for (;;) {
            const char byte = *left;
            if (byte != *right) {
                same = false;
                break;
            }
            if (byte == '\0') {
                same = true;
                break;
            }
            ++left;
            ++right;
        }
        if (same) {
            fresh = false;
            file = create(scratch, 0x80000000u, 0, nullptr, 3, 0x100,
                          nullptr);
            if (file != kInvalidFile) {
                const unsigned length =
                    ::nfs::platform::files::Size(file, nullptr);
                if (Current()->resumePosition !=
                    length) {
                    ::nfs::platform::CloseHandle(file);
                    file = kInvalidFile;
                } else {
                    const unsigned chunk = FileSettings().transferChunkBytes;
                    void* const block = __builtin_alloca((chunk + 3) & ~3u);
                    auto const read = ::nfs::platform::files::CaptureRead();
                    unsigned got;
                    read(file, block, chunk, &got, nullptr);
                    while (got == FileSettings().transferChunkBytes) {
                        sum = static_cast<unsigned short>(
                            FileChecksums::Accumulate(static_cast<const unsigned char*>(block),
                                       static_cast<int>(FileSettings().transferChunkBytes), sum));
                        read(file, block, FileSettings().transferChunkBytes,
                             &got, nullptr);
                    }
                    ::nfs::platform::CloseHandle(file);
                    file = kInvalidFile;
                    if (Current()->resumeChecksum == sum) {
                        file = create(scratch, 0x40000000u, 0, nullptr, 3,
                                      0x100, nullptr);
                        ::nfs::platform::files::Seek(
                            file,
                            static_cast<int>(Current()->resumePosition),
                            nullptr, 0);
                    } else {
                        sum = 0xfbea;
                    }
                }
            }
            DiskCacheHeader* const now = Current();
            now->resumeChecksum = 0;
            now->resumeName[0] = '\0';
            now->resumePosition = 0;
            if (file == kInvalidFile) {
                fresh = true;
            }
        }
    }
    if (fresh) {
        file = create(scratch, 0x40000000u, 0, nullptr, 2, 0x100, nullptr);
        if (file == kInvalidFile) {
            FileSync::Close(static_cast<FileHandleRecord*>(stream), 0x64u);
            return false;
        }
    }

    DiskCacheEntry* entry = nullptr;
    state = Current();
    if (state != nullptr) {
        entry = Find(name, state);
    }
    if (entry == nullptr) {
        entry = Insert(name);
    }

    const unsigned written =
        CopyToNativeFile(static_cast<FileHandleRecord*>(stream), file, tag, &sum);
    ::nfs::platform::CloseHandle(file);

    if (PrefetchWorker::Current().quit != 0 || written == 0xffffffffu) {
        DiskCacheHeader* const now = Current();
        now->resumePosition = written;
        ::nfs::CopyText(&now->resumeName[0], name);
        now->resumeChecksum = sum;
        PrefetchWorker::Current().cacheDirty = 1;
    } else {
        auto* const lock = &PrefetchWorker::Current().lock;
        ::nfs::thread::SystemMutex::Lock(lock);
        DiskCacheHeader* const now = Current();
        const long long grown =
            AddWide(static_cast<long long>(static_cast<int>(written)),
                    WideValue(now->totalLow, static_cast<int>(now->totalHigh)));
        if (grown < WideValue(FileSettings().maximumCacheBytesLow,
                               FileSettings().maximumCacheBytesHigh) &&
            spare > WideValue(FileSettings().minimumFreeBytesLow,
                               FileSettings().minimumFreeBytesHigh)) {
            now->totalLow = static_cast<unsigned>(grown);
            now->totalHigh =
                static_cast<unsigned>(static_cast<unsigned long long>(grown) >>
                                      32);
            ::nfs::platform::files::Move(scratch, target);
            entry->held = 1;
            stored = true;
        } else {
            ::nfs::platform::files::Remove(scratch);
        }
        ::nfs::thread::SystemMutex::Unlock(lock);
    }

    FileSync::Close(static_cast<FileHandleRecord*>(stream), 0x64u);
    return stored;
}

}  // namespace nfs::file
