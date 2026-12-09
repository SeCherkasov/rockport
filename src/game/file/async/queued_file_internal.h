#pragma once

#include "game/file/async/queuedfile.h"
#include "game/file/file_storage.h"
#include "core/original_data/shared/objects.h"
#include "game/file/original_data/objects.h"
#include "game/file/async/queued_file_service.h"
#include "game/memory/pools/slotpool.h"
#include "core/original.h"

namespace nfs::file::queued_detail {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline int Add(int value, unsigned amount) {
    return static_cast<int>(static_cast<unsigned>(value) + amount);
}
inline QueuedFileLink& Link(QueuedFile* file) {
    return *reinterpret_cast<QueuedFileLink*>(file);
}
inline QueuedFile* PendingSentinel() {
    return reinterpret_cast<QueuedFile*>(PendingQueuedFileRing());
}
inline QueuedFileLink& Pending() { return *PendingQueuedFileRing(); }
inline QueuedFile* RunningSentinel() {
    return reinterpret_cast<QueuedFile*>(NFS_AT_INT(bss_009259B0));
}
inline QueuedFileLink& Running() { return Link(RunningSentinel()); }
inline memory::SlotPool* Pool() {
    return QueuedFileService::RequestPool();
}
inline void Unlink(QueuedFile* file) {
    QueuedFile* const next = file->link.next;
    QueuedFile* const previous = file->link.previous;
    Link(previous).next = next;
    Link(next).previous = previous;
}
inline void Append(QueuedFileLink& ring, QueuedFile* sentinel, QueuedFile* file) {
    QueuedFile* const tail = ring.previous;
    Link(tail).next = file;
    ring.previous = file;
    file->link.previous = tail;
    file->link.next = sentinel;
}
}  // namespace nfs::file::queued_detail
