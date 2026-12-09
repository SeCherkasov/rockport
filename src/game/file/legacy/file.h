#pragma once

#include "game/file/bfile_system.h"
#include "game/file/cache/bfile_cache.h"
#include "game/file/bfile_backend.h"
#include "game/file/async/file_sync.h"
#include "game/thread/timers.h"
#include "game/memory/allocation/heap.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::file {

// 0x0065AD80. Take a handle apart: flush what is buffered, free the buffer,
// unlink it, and either drop a cache reference or close the backend. It does
// NOT free the handle itself — all fifteen callers follow it with a free back
// to kPool, and one of them is a scalar-deleting destructor.
void NFS_THISCALL HandleDestroy(FileHandle* self);

// 0x0065AE90. That destructor: the same body, then the free if bit 0 of the
// flag argument is set.
FileHandle* NFS_THISCALL HandleDelete(FileHandle* self, unsigned flags);

// 0x0065E720. Put this handle's backend into the cache, if it is cacheable.
void NFS_THISCALL HandleCache(FileHandle* self);

// 0x0064D7C0. Push whatever is in the write buffer at the platform.
void NFS_THISCALL HandleFlush(FileHandle* self);

// 0x0064D5D0. How many requests are outstanding across all handles.
int PendingRequests();

// Compatibility entry points delegate to the canonical owners.
inline FileHandle* Open(const char* path, int mode, int unread) {
    return BFileSystem::Open(path, mode, static_cast<unsigned>(unread));
}
inline void QueueRead(FileHandle* self, void* dst, int length,
                      void (*done)(void*), void* context) {
    self->QueueRead(dst, length, done, context);
}
inline void QueueWrite(FileHandle* self, const void* data, int length) {
    self->Write(data, static_cast<unsigned>(length));
}
inline CacheEntry* CacheCreate(const char* name, void* backend, int length) {
    return static_cast<CacheEntry*>(BFileCache::Create(name, backend, static_cast<unsigned>(length)));
}
inline void ServiceCompletions() { BFileSystem::ServiceCompletions(); }
// 0x007EC59C is a cooperative yield.
inline void Yield() { ::nfs::thread::ServiceTimers(); }

inline void PlatformWrite(void* backend, int offset, void* data, int length, int priority) {
    FileSync::Write(static_cast<FileHandleRecord*>(backend), static_cast<unsigned>(offset), data,
                    static_cast<unsigned>(length), static_cast<unsigned>(priority));
}

}  // namespace nfs::file
