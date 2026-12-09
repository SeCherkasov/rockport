#pragma once

#include "core/original.h"
#include "game/file/bfile_records.h"
#include "game/file/async/queuedfile.h"

namespace nfs::memory { struct SlotPool; }

namespace nfs::file {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned deferredCallbackCount __asm__("deferredCallbackCount");
extern int queuedFilePriorityThreshold __asm__("queuedFilePriorityThreshold");
extern int pendingResourceCount __asm__("pendingResourceCount");
extern memory::SlotPool* fileRequestPool __asm__("fileRequestPool");
extern int pendingFileRequests __asm__("pendingFileRequests");
extern QueuedFileLink pendingQueuedFileRing __asm__("pendingQueuedFileRing");
extern ListNode resourceFileRing __asm__("resourceFileRing");
#endif

[[gnu::always_inline]] inline int& QueuedFilePriorityThreshold() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return queuedFilePriorityThreshold;
#else
    return *reinterpret_cast<int*>(0x009258f4u);
#endif
}

[[gnu::always_inline]] inline unsigned& DeferredCallbackCount() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return deferredCallbackCount;
#else
    return *reinterpret_cast<unsigned*>(NFS_DATA(0x0092585cu));
#endif
}

[[gnu::always_inline]] inline int& PendingResourceCount() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return pendingResourceCount;
#else
    return *reinterpret_cast<int*>(NFS_DATA(0x00925858u));
#endif
}

[[gnu::always_inline]] inline memory::SlotPool** FileRequestPoolAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &fileRequestPool;
#else
    return reinterpret_cast<memory::SlotPool**>(NFS_DATA(0x00925914u));
#endif
}

[[gnu::always_inline]] inline int* PendingFileRequestCountAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &pendingFileRequests;
#else
    return reinterpret_cast<int*>(NFS_DATA(0x00925928u));
#endif
}

[[gnu::always_inline]] inline QueuedFileLink* PendingQueuedFileRing() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &pendingQueuedFileRing;
#else
    return reinterpret_cast<QueuedFileLink*>(NFS_DATA(0x00925b1cu));
#endif
}

[[gnu::always_inline]] inline ListNode* ResourceFileRing() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &resourceFileRing;
#else
    return reinterpret_cast<ListNode*>(NFS_DATA(0x009259a4u));
#endif
}
}  // namespace nfs::file
