#include "game/file/filesystem/system.h"
#include "game/file/filesystem/record_queue.h"

namespace nfs::file {
FileHandleRecord* FileHandleQueue::PopFront() {
    return reinterpret_cast<FileHandleRecord*>(FileRecordQueue::PopFront(FileRecordQueue::Borrow(this)));
}
void FileHandleQueue::PushFront(FileHandleRecord* record) {
    record->next = head;
    ++count;
    head = record;
    if (record->next == nullptr) tail = record;
}
void FileHandleQueue::PushBack(FileHandleRecord* record) {
    FileRecordQueue::PushBack(FileRecordQueue::Borrow(this), FileRecordQueue::BorrowLink(record));
}
void FileHandleQueue::Clear() {
    FileRecordQueue::ClearLinks(FileRecordQueue::Borrow(this));
}
FileDeviceWorker* FileDeviceQueue::PopFront() {
    return reinterpret_cast<FileDeviceWorker*>(FileRecordQueue::PopFront(FileRecordQueue::Borrow(this)));
}
void FileDeviceQueue::PushBack(FileDeviceWorker* record) {
    FileRecordQueue::PushBack(FileRecordQueue::Borrow(this), FileRecordQueue::BorrowLink(record));
}
bool FileDeviceQueue::Erase(FileDeviceWorker* device) {
    if (device == head) {
        --count;
        if (device == tail) {
            head = nullptr;
            tail = nullptr;
        } else {
            head = device->nextSlot;
        }
        device->nextSlot = nullptr;
        return true;
    }
    FileDeviceWorker* previous = head;
    if (previous == nullptr) return false;
    while (previous->nextSlot != nullptr) {
        if (previous->nextSlot == device) break;
        previous = previous->nextSlot;
    }
    if (previous->nextSlot == nullptr || previous->nextSlot != device) return false;
    --count;
    previous->nextSlot = device->nextSlot;
    if (device == tail) tail = previous;
    device->nextSlot = nullptr;
    return true;
}
void FileDeviceQueue::Clear() {
    FileRecordQueue::ClearLinks(FileRecordQueue::Borrow(this));
}
}  // namespace nfs::file
