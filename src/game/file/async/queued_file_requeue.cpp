#include "game/file/async/queued_file_service.h"
#include "game/file/async/queued_file_internal.h"
#include "game/string/shared_string_pool.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {
void NFS_THISCALL SortPass_462830(void* ring, int (*compare)(void*, void*));
}
namespace nfs::dead {
void* NFS_THISCALL SpliceAllBefore_45d3d0(void* ring, void* source);
}

namespace nfs::file {
namespace {
volatile QueuedFileLink& Links(QueuedFile* file) {
    return *reinterpret_cast<volatile QueuedFileLink*>(file);
}
struct RequeueOperation {
    QueuedFileLink local;
    const char* name;
    volatile bool armed;
};
QueuedFile* Sentinel(RequeueOperation& operation) {
    return reinterpret_cast<QueuedFile*>(&operation.local);
}
void CleanupRequeue(void* payload) {
    auto& operation = *static_cast<RequeueOperation*>(payload);
    if (!operation.armed) return;
    operation.armed = false;
    QueuedFile* const sentinel = Sentinel(operation);
    QueuedFile* file = Links(sentinel).next;
    while (file != sentinel) {
        // Own EH action87A0F0 ->65C920 reads previous BEFORE next.
        QueuedFile* const previous = Links(file).previous;
        QueuedFile* const next = Links(file).next;
        Links(previous).next = next;
        Links(next).previous = previous;
        file->Destroy();
        QueuedFileService::RequestPool()->ReleaseObject(file);
        file = Links(sentinel).next;
    }
}
void Requeue(void* payload) {
    auto& operation = *static_cast<RequeueOperation*>(payload);
    QueuedFile* const pending = queued_detail::PendingSentinel();
    QueuedFile* const local = Sentinel(operation);
    QueuedFile* file = Links(pending).next;
    if (file != pending) {
        const char* const name = operation.name;
        for (;;) {
            const char* const candidate = static_cast<volatile QueuedFile*>(file)->name;
            QueuedFile* const next = Links(file).next;
            if (str::CompareNoCase(candidate, name) == 0) {
                QueuedFile* const after = Links(file).next;
                QueuedFile* const before = Links(file).previous;
                Links(before).next = after;
                Links(after).previous = before;
                QueuedFile* const tail = Links(local).previous;
                Links(tail).next = file;
                Links(local).previous = file;
                Links(file).previous = tail;
                Links(file).next = local;
            }
            file = next;
            if (file == pending) break;
        }
    }
    // Native65D77A..788 retains this read-only walk before sorting.
    QueuedFile* cursor = Links(local).next;
    while (cursor != local) cursor = Links(cursor).next;
    stl::SortPass_462830(&operation.local, &QueuedFile::OffsetPrecedes);
    dead::SpliceAllBefore_45d3d0(pending, &operation.local);

    file = Links(local).next;
    // Native65D7B1 disarms state0 before normal retirement can throw.
    operation.armed = false;
    while (file != local) {
        QueuedFile* const next = Links(file).next;
        QueuedFile* const previous = Links(file).previous;
        Links(previous).next = next;
        Links(next).previous = previous;
        const char* const name = static_cast<volatile QueuedFile*>(file)->name;
        str::SharedStringPool::Current().Release(name);
        QueuedFileService::RequestPool()->ReleaseObject(file);
        file = Links(local).next;
    }
}
}  // namespace

void QueuedFileService::RequeueByName(const char* name) {
    RequeueOperation operation;
    QueuedFile* const sentinel = Sentinel(operation);
    operation.local.next = sentinel;
    operation.local.previous = sentinel;
    operation.name = name;
    operation.armed = true;
    platform::RunWithRuntimeCleanup(Requeue, CleanupRequeue, &operation);
}
int QueuedFile::OffsetPrecedes(void* first, void* second) {
    const int left = static_cast<volatile QueuedFile*>(first)->offset;
    const int right = static_cast<volatile QueuedFile*>(second)->offset;
    return left <= right ? 1 : 0;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0065d6f0, nfs::file::QueuedFileService::RequeueByName);
NFS_DIAGNOSTIC_CODE(0x0065d6f0, nfs::file::QueuedFileService::RequeueByName);
NFS_BIND_CODE(0x0064ccf0, nfs::file::QueuedFile::OffsetPrecedes);
NFS_DIAGNOSTIC_CODE(0x0064ccf0, nfs::file::QueuedFile::OffsetPrecedes);
