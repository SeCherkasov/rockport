#pragma once

#include "game/file/async/queuedfile.h"

namespace nfs::file {
struct QueuedFileBundle {
    void* buffer;
    int start;
    int end;
    int totalBytes;
    unsigned short pool;
    short count;
    QueuedFile* files[10];
    unsigned unk_3c[3];

    __attribute__((noipa, force_align_arg_pointer))
    static QueuedFileBundle* Construct(void* storage);
    void Destroy();
    QueuedFileBundle* Delete(unsigned flags);
    __attribute__((noipa, force_align_arg_pointer))
    QueuedFileBundle* DeleteIncoming(const volatile unsigned& flags);
    bool TryAdd(QueuedFile* file);
    void BeginRead();
    void Deliver(int status);
    static void ReadDone(void* bundle, int status);
};
static_assert(sizeof(QueuedFileBundle) == 0x48);
static_assert(offsetof(QueuedFileBundle, start) == 4);
static_assert(offsetof(QueuedFileBundle, end) == 8);
static_assert(offsetof(QueuedFileBundle, totalBytes) == 0x0c);
static_assert(offsetof(QueuedFileBundle, pool) == 0x10);
static_assert(offsetof(QueuedFileBundle, count) == 0x12);
static_assert(offsetof(QueuedFileBundle, files) == 0x14);
}  // namespace nfs::file
