#pragma once

#include <cstddef>
#include "game/file/cache/disk_cache.h"
#include "game/thread/system_mutex.h"

namespace nfs::file {
struct PrefetchFile {
    PrefetchFile* next;
    char name[0x104];
    int priority;
};
static_assert(sizeof(PrefetchFile) == 0x10c);
static_assert(offsetof(PrefetchFile, next) == 0);
static_assert(offsetof(PrefetchFile, name) == 4);
static_assert(offsetof(PrefetchFile, priority) == 0x108);

struct PrefetchFileQueue {
    PrefetchFile* head;
    PrefetchFile* tail;
    unsigned count;

    PrefetchFile* Pop();
    void Clear();
    void Insert(PrefetchFile* file, int priority);
};
static_assert(sizeof(PrefetchFileQueue) == 0xc);
static_assert(offsetof(PrefetchFileQueue, head) == 0);
static_assert(offsetof(PrefetchFileQueue, tail) == 4);
static_assert(offsetof(PrefetchFileQueue, count) == 8);

// The worker owns all state used by its startup, cache and shutdown paths.
struct PrefetchWorker {
    struct ThreadRecord {
        unsigned unk_00;
        void* handle;
        unsigned id;
    };
    static_assert(sizeof(ThreadRecord) == 0xc);
    static_assert(offsetof(ThreadRecord, handle) == 4);

    volatile unsigned char quit;
    volatile unsigned char cacheDirty;
    unsigned char unk_02[2];
    unsigned char event[8];
    ThreadRecord thread;
    volatile unsigned char awake;
    volatile unsigned char pause;
    volatile unsigned char unk_1a;
    volatile unsigned char cacheEnabled;
    DiskCacheHeader* cache;
    nfs::thread::SystemMutex lock;
    PrefetchFileQueue queued;

    static PrefetchWorker& Current();
    static int RegisterQueueCleanup();
    static void ClearQueuedFiles();
    unsigned SetThreadRunning(unsigned run) const;
    void Start(const char* list);
    int Run();
    void Stop();
    int Status() const;
    void Pause();
    int Wake();

private:
    static PrefetchFile* AllocateFile(unsigned line);
    static void ReleaseBlock(void* block);
    void CountCachedFile(PrefetchFile* file, void* handle);
    void LoadCache();
    void QueueList(const char* list);
};
static_assert(sizeof(PrefetchWorker) == 0x48);
static_assert(offsetof(PrefetchWorker, cacheDirty) == 1);
static_assert(offsetof(PrefetchWorker, event) == 4);
static_assert(offsetof(PrefetchWorker, thread) == 0xc);
static_assert(offsetof(PrefetchWorker, awake) == 0x18);
static_assert(offsetof(PrefetchWorker, pause) == 0x19);
static_assert(offsetof(PrefetchWorker, cacheEnabled) == 0x1b);
static_assert(offsetof(PrefetchWorker, cache) == 0x1c);
static_assert(offsetof(PrefetchWorker, lock) == 0x20);
static_assert(offsetof(PrefetchWorker, queued) == 0x3c);
}  // namespace nfs::file
