#include "game/file/filesystem/platform_settings.h"
#include "game/file/cache/disk_cache.h"
#include "game/file/cache/prefetch_worker.h"
#include "game/file/async/file_requests.h"
#include "game/file/async/operations.h"
#include "game/file/checksums.h"
#include "platform/files.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "game/file/original_data/objects.h"

namespace nfs::file {
namespace {
unsigned ChunkBytes() { return FileSettings().transferChunkBytes; }
}
unsigned DiskFileCache::CopyToNativeFile(FileHandleRecord* source, void* destination,
                                        unsigned priority, unsigned short* checksum) {
    const unsigned bytes = ChunkBytes();
    void* blocks[2];
    blocks[0] = __builtin_alloca((bytes + 3u) & ~3u);
    blocks[1] = __builtin_alloca((bytes + 3u) & ~3u);
    unsigned position = platform::files::Seek(destination, 0, nullptr, 1);
    unsigned operations[2];
    unsigned current = 0;
    operations[0] = FileRequests::Read(source, position, blocks[0], ChunkBytes(), priority, 0);
    for (;;) {
        const unsigned next = current ^ 1u;
        const unsigned chunk = ChunkBytes();
        operations[next] = FileRequests::Read(source, chunk + position, blocks[next], chunk, priority, 0);
        FileOperations::Wait(operations[current]);
        const unsigned count = static_cast<unsigned>(FileOperations::Complete(operations[current]));
        unsigned written;
        if (platform::files::Write(destination, blocks[current], count, &written, nullptr) == 0) {
            position = ~0u;
            current = next;
            break;
        }
        *checksum = static_cast<unsigned short>(FileChecksums::Accumulate(
            static_cast<const unsigned char*>(blocks[current]), static_cast<int>(count), *checksum));
        position += count;
        current = next;
        if (count != ChunkBytes()) break;
        if (PrefetchWorker::Current().quit != 0) break;
    }
    FileOperations::Complete(operations[current]);
    return position;
}
unsigned CopyToFile_7eee8a(void* source, void* destination, unsigned priority, unsigned short* checksum) {
    return DiskFileCache::CopyToNativeFile(static_cast<FileHandleRecord*>(source), destination, priority, checksum);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007eee8a, nfs::file::CopyToFile_7eee8a);
NFS_DIAGNOSTIC_CODE(0x007eee8a, nfs::file::CopyToFile_7eee8a);
