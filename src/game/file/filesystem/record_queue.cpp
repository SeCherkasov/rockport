#include "game/file/filesystem/record_queue.h"
#include "core/hook.h"

namespace nfs::file {
FileRecordQueue::Link* NFS_THISCALL FileRecordQueue::PopFront(FileRecordQueue* self) {
    Link* const record = self->head;
    if (record == nullptr) return nullptr;
    if (record == self->tail) {
        self->tail = nullptr;
        self->head = nullptr;
    } else {
        self->head = record->next;
    }
    --self->count;
    record->next = nullptr;
    return record;
}

void NFS_THISCALL FileRecordQueue::PushBack(FileRecordQueue* self, Link* record) {
    Link* const previous = self->tail;
    record->next = nullptr;
    ++self->count;
    self->tail = record;
    if (previous == nullptr) self->head = record;
    else previous->next = record;
}

void FileRecordQueue::ClearLinks(FileRecordQueue* self) {
    Link* record = self->head;
    if (record != nullptr) {
        Link* next = record->next;
        while (next != nullptr) {
            record->next = nullptr;
            record = next;
            next = record->next;
        }
    }
    self->tail = nullptr;
    self->head = nullptr;
    self->count = 0;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007ee583, nfs::file::FileRecordQueue::PopFront);
NFS_DIAGNOSTIC_CODE(0x007ee583, nfs::file::FileRecordQueue::PopFront);
NFS_BIND_CODE(0x007ee5c3, nfs::file::FileRecordQueue::PopFront);
NFS_DIAGNOSTIC_CODE(0x007ee5c3, nfs::file::FileRecordQueue::PopFront);
NFS_BIND_CODE(0x007efeb8, nfs::file::FileRecordQueue::PopFront);
NFS_DIAGNOSTIC_CODE(0x007efeb8, nfs::file::FileRecordQueue::PopFront);
NFS_BIND_CODE(0x007ee563, nfs::file::FileRecordQueue::PushBack);
NFS_DIAGNOSTIC_CODE(0x007ee563, nfs::file::FileRecordQueue::PushBack);
NFS_BIND_CODE(0x007ee5a3, nfs::file::FileRecordQueue::PushBack);
NFS_DIAGNOSTIC_CODE(0x007ee5a3, nfs::file::FileRecordQueue::PushBack);
NFS_BIND_CODE(0x007efe98, nfs::file::FileRecordQueue::PushBack);
NFS_DIAGNOSTIC_CODE(0x007efe98, nfs::file::FileRecordQueue::PushBack);
