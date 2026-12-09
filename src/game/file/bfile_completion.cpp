#include "game/file/bfile_system.h"
#include "game/file/async/file_requests.h"
#include "game/file/async/operations.h"
#include "game/file/filesystem/disculatordriver.h"
#include "game/thread/system_mutex.h"
#include "game/time/clock.h"
#include "core/hook.h"

namespace nfs::file {
namespace {
void PublishCompleted(BFileRequest* request) {
    ListNode* const next = request->link.next;
    ListNode* const previous = request->link.prev;
    previous->next = next;
    next->prev = previous;
    ListNode* const head = CompletedFileRequests();
    ListNode* const tail = head->prev;
    tail->next = &request->link;
    head->prev = &request->link;
    request->link.prev = tail;
    request->link.next = head;
}
}

void BFileSystem::ReadCompleted(void* operation, int, void* context) {
    auto* const request = static_cast<BFileRequest*>(context);
    (void)time::ReadTicker();
    auto& mutex = RequestMutex();
    mutex.Lock();
    FileOperations::Complete(reinterpret_cast<unsigned>(operation));
    PublishCompleted(request);
    void* const backend = request->operation;
    if (backend != nullptr) {
        const unsigned close = FileRequests::Close(static_cast<FileHandleRecord*>(backend), 100, 0);
        FileOperations::OnDone(close, &DisculatorDriver::CompleteClose);
    }
    mutex.Unlock();
}

void BFileSystem::BackendReady(void* operation, int, void* context) {
    auto* const request = static_cast<BFileRequest*>(context);
    (void)time::ReadTicker();
    void* const result = reinterpret_cast<void*>(
        static_cast<unsigned>(FileOperations::Complete(reinterpret_cast<unsigned>(operation))));
    BFile* const file = request->file;
    if (file->backend == nullptr) file->backend = result;
    else request->operation = result;
    if (file->backend != nullptr) {
        const unsigned read = FileRequests::Read(static_cast<FileHandleRecord*>(result),
            static_cast<unsigned>(request->offset), request->destination,
            static_cast<unsigned>(request->length), 100, reinterpret_cast<unsigned>(request));
        FileOperations::OnDone(read, &BFileSystem::ReadCompleted);
        return;
    }
    auto& mutex = RequestMutex();
    mutex.Lock();
    PublishCompleted(request);
    mutex.Unlock();
}
}
NFS_BIND_CODE(0x0065ae20, nfs::file::BFileSystem::ReadCompleted);
NFS_DIAGNOSTIC_CODE(0x0065ae20, nfs::file::BFileSystem::ReadCompleted);
NFS_BIND_CODE(0x0065d8c0, nfs::file::BFileSystem::BackendReady);
NFS_DIAGNOSTIC_CODE(0x0065d8c0, nfs::file::BFileSystem::BackendReady);
