#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::file {

// Borrowed queue header shared by handle records, device slots and prefetch
// records. These queues own links only; their callers own the record storage.
struct __attribute__((may_alias)) FileRecordQueue {
    struct __attribute__((may_alias)) Link {
        Link* next;
    };

    Link* head;
    Link* tail;
    unsigned count;

    static FileRecordQueue* Borrow(void* header) {
        return reinterpret_cast<FileRecordQueue*>(header);
    }
    static Link* BorrowLink(void* record) {
        return reinterpret_cast<Link*>(record);
    }

    static Link* NFS_THISCALL PopFront(FileRecordQueue* self);
    static void NFS_THISCALL PushBack(FileRecordQueue* self, Link* record);
    static void ClearLinks(FileRecordQueue* self);
};
static_assert(sizeof(FileRecordQueue) == 0xc);
static_assert(offsetof(FileRecordQueue, head) == 0);
static_assert(offsetof(FileRecordQueue, tail) == 4);
static_assert(offsetof(FileRecordQueue, count) == 8);
static_assert(offsetof(FileRecordQueue::Link, next) == 0);

}  // namespace nfs::file
