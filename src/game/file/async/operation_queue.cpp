#include "game/file/async/operation.h"
#include "core/hook.h"

namespace nfs::file {
FileOperation* FileOperation::Next() const {
    return nextHook != nullptr
        ? reinterpret_cast<FileOperation*>(static_cast<unsigned char*>(nextHook) - 8)
        : nullptr;
}
void FileOperationQueue::PushFront(FileOperation* operation) {
    operation->nextHook = head != nullptr ? &head->nextHook : nullptr;
    ++count;
    head = operation;
    // Retain the post-store read: the queue and operation may alias.
    if (operation->nextHook == nullptr) {
        tail = operation;
    }
}
FileOperation* FileOperationQueue::PopFront() {
    FileOperation* const operation = head;
    if (operation == nullptr) {
        return nullptr;
    }
    if (operation == tail) {
        tail = nullptr;
        head = nullptr;
    } else {
        head = operation->Next();
    }
    --count;
    operation->nextHook = nullptr;
    return operation;
}
void FileOperationQueue::InsertAfter(FileOperation* previous,
                                      FileOperation* operation) {
    if (previous == nullptr) {
        PushFront(operation);
        return;
    }
    if (previous->nextHook == nullptr) {
        tail = operation;
    }
    void* const following = previous->nextHook;
    operation->nextHook = following;
    previous->nextHook = &operation->nextHook;
    ++count;
}
void FileOperationQueue::PushBack(FileOperation* operation) {
    void* const tailHook = tail != nullptr ? &tail->nextHook : nullptr;
    void* const hook = &operation->nextHook;
    operation->nextHook = nullptr;
    ++count;
    tail = operation;
    if (tailHook == nullptr) {
        head = operation;
    } else {
        *static_cast<void**>(tailHook) = hook;
    }
}
bool FileOperationQueue::Erase(FileOperation* operation) {
    if (operation == head) {
        --count;
        if (operation == tail) {
            head = nullptr;
            tail = nullptr;
        } else {
            head = operation->Next();
        }
        operation->nextHook = nullptr;
        return true;
    }
    if (head == nullptr) return false;
    void* const target = operation != nullptr ? &operation->nextHook : nullptr;
    FileOperation* previous = head;
    while (previous->nextHook != nullptr) {
        if (previous->nextHook == target) break;
        previous = previous->Next();
    }
    if (previous->nextHook == nullptr || previous->nextHook != target) return false;
    --count;
    previous->nextHook = operation->nextHook;
    if (operation == tail) tail = previous;
    operation->nextHook = nullptr;
    return true;
}
FileOperation* NFS_THISCALL FileOperationQueue::Find(FileOperationQueue* queue,
        unsigned handle, unsigned char unlink) {
    for (FileOperation* operation = queue->head; operation != nullptr;
         operation = operation->Next()) {
        if (operation->handle == handle) {
            if (unlink != 0) queue->Erase(operation);
            return operation;
        }
    }
    return nullptr;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007ed713, nfs::file::FileOperationQueue::Find);
NFS_DIAGNOSTIC_CODE(0x007ed713, nfs::file::FileOperationQueue::Find);
