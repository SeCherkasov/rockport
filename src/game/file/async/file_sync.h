#pragma once
#include "game/file/async/operation.h"

namespace nfs::file {
// Synchronous clients use the same request queue and collector as streaming.
class FileSync {
public:
    static FileHandleRecord* Open(const char* path, unsigned mode, unsigned priority);
    static int Read(FileHandleRecord* file, int offset, void* buffer, int bytes, unsigned priority);
    static int Write(FileHandleRecord* file, unsigned offset, const void* buffer, unsigned bytes, unsigned priority);
    static int Close(FileHandleRecord* file, unsigned priority);
    static unsigned long long Size(FileHandleRecord* file, unsigned priority);
    static int Exists(const char* path, unsigned priority);
    static int Remove(const char* path, unsigned priority);

    // Native fronts leave the collector's high word in EDX. Game clients
    // above use the pointer, byte count or status in the low word.
    static unsigned long long OpenResult(const char* path, unsigned mode, unsigned priority);
    static unsigned long long ReadResult(FileHandleRecord* file, int offset, void* buffer,
        int bytes, unsigned priority);
    static unsigned long long WriteResult(FileHandleRecord* file, unsigned offset,
        const void* buffer, unsigned bytes, unsigned priority);
    static unsigned long long CloseResult(FileHandleRecord* file, unsigned priority);
    static unsigned long long ExistsResult(const char* path, unsigned priority);
    static unsigned long long ExistsWithDefaultPriority(const char* path);
    static unsigned long long RemoveResult(const char* path, unsigned priority);
};
}  // namespace nfs::file
