#include "core/hook.h"
#include "game/file/async/async_file_internal.h"
#include "game/file/async/file_requests.h"
#include "game/thread/timers.h"
#include <new>

namespace nfs::file::async_detail {
constinit AsyncFilePoolState gAsyncFilePoolState{};

void* ClearAsyncFilePoolMutex() {
    return thread::SystemMutex::ClearStorage(Lock());
}
}  // namespace nfs::file::async_detail

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
using namespace async_detail;

void AsyncFileService::CreatePool(int count, unsigned flags) {
    if (Table() != nullptr || count > 0x100) return;
    AllocationNote notes[5];
    Notes(notes, 0x1f2, NFS_AT_INT(rdata_008C81F8), flags);
    const unsigned size = static_cast<unsigned>(count) * 0x30;
    Count() = count;
    auto* const block = static_cast<AsyncFileRequest*>(Allocate(size, notes));
    Table() = block;
    FreeQueue().head = block;
    FreeQueue().tail = reinterpret_cast<AsyncFileRequest*>(
        reinterpret_cast<unsigned>(block) + size - 0x30);
    ::nfs::thread::SystemMutex::Initialize(Lock());
    AsyncFileRequest* const base = Table();
    for (int index = 0; index < count; ++index) {
        auto* const record = ::new (reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(base) + static_cast<unsigned>(index) * 0x30)) AsyncFileRequest;
        record->ticket = static_cast<unsigned>(index);
        record->operation = 0;
        record->next = reinterpret_cast<AsyncFileRequest*>(reinterpret_cast<unsigned>(record) + 0x30);
    }
    // The original clears this word even for a zero/negative pool count.
    *reinterpret_cast<AsyncFileRequest**>(reinterpret_cast<unsigned>(base) + size - 0x2c) = nullptr;
}

AsyncFileRequest* AsyncFileService::Find(int ticket) {
    if (ticket < 0x100) return nullptr;
    const int index = ticket & 0xff;
    if (index >= Count()) return nullptr;
    AsyncFileRequest* const request = Table() + index;
    return request->ticket == static_cast<unsigned>(ticket) ? request : nullptr;
}

unsigned AsyncFileService::QueueOpen(const char* name, unsigned flags) {
    AsyncFileRequest* const request = FreeQueue().Pop();
    if (request == nullptr) return 0;
    request->BeginTransfer(AsyncFileRequest::BufferMode::AllocateAfterSize);
    request->offset = 0;
    request->remaining = flags;
    request->cursor = 0;
    request->operation = FileRequests::Open(name, 1, 100, reinterpret_cast<unsigned>(request));
    if (request->operation == 0) return 0;
    FileOperations::OnDone(request->operation, &AsyncFileRequest::OpenCompleted);
    return request->ticket;
}

unsigned AsyncFileService::ReadFile(const char* name, void* buffer, unsigned bytes) {
    AsyncFileRequest* const request = FreeQueue().Pop();
    // This entry assumes a free record and a nonzero open operation.
    request->BeginTransfer(AsyncFileRequest::BufferMode::Borrowed);
    request->offset = 0;
    request->remaining = bytes;
    request->cursor = reinterpret_cast<unsigned>(buffer);
    request->operation = FileRequests::Open(name, 1, 100, reinterpret_cast<unsigned>(request));
    FileOperations::OnDone(request->operation, &AsyncFileRequest::OpenCompleted);
    return request->ticket;
}

unsigned AsyncFileService::Read(FileHandleRecord* file, int offset, void* buffer, unsigned bytes) {
    AsyncFileRequest* const request = FreeQueue().Pop();
    if (request == nullptr) return 0;
    request->BeginTransfer(AsyncFileRequest::BufferMode::Borrowed);
    request->file = file;
    request->offset = static_cast<unsigned>(offset);
    request->remaining = bytes;
    request->cursor = reinterpret_cast<unsigned>(buffer);
    const unsigned limit = Chunk();
    const unsigned count = bytes > limit ? limit : bytes;
    request->operation = FileRequests::Read(file, static_cast<unsigned>(offset), buffer,
                                           count, 100, reinterpret_cast<unsigned>(request));
    if (request->operation == 0) return 0;
    FileOperations::OnDone(request->operation, &AsyncFileRequest::ReadCompleted);
    return request->ticket;
}

void AsyncFileService::SetCallback(int ticket, AsyncFileRequest::ClientCompletion* callback) {
    const AsyncFileCallbackArguments arguments{ticket, callback};
    SetCallbackBorrowed(&arguments);
}

void AsyncFileService::SetCallbackBorrowed(const volatile AsyncFileCallbackArguments* arguments) {
    AsyncFileRequest* const request = Find(arguments->ticket);
    if (request == nullptr) return;
    volatile AsyncFileRequest& fields = *request;
    if (fields.completion != nullptr) return;
    ::nfs::thread::SystemMutex::Lock(Lock());
    auto* const callback = arguments->callback;
    const bool done = fields.operation == 0;
    fields.completion = callback;
    ::nfs::thread::SystemMutex::Unlock(Lock());
    if (done) CallbackReply(callback, static_cast<unsigned>(arguments->ticket));
}

int AsyncFileService::IsDone(int ticket) {
    ::nfs::thread::SystemMutex::Lock(Lock());
    AsyncFileRequest* const request = Find(ticket);
    const int answer = request == nullptr ? -1 : (request->operation == 0 ? 1 : 0);
    ::nfs::thread::SystemMutex::Unlock(Lock());
    return answer;
}

int AsyncFileService::TakeResult(int ticket, unsigned* buffer, unsigned* bytes) {
    const AsyncFileResultArguments arguments{ticket, buffer, bytes};
    return TakeResultBorrowed(&arguments);
}

int AsyncFileService::TakeResultBorrowed(const volatile AsyncFileResultArguments* arguments) {
    unsigned cancelled = 0;
    ::nfs::thread::SystemMutex::Lock(Lock());
    AsyncFileRequest* const request = Find(arguments->ticket);
    if (request != nullptr) {
        cancelled = request->cancelRequested;
        if (cancelled == 0) request->claimed = 1;
    }
    ::nfs::thread::SystemMutex::Unlock(Lock());
    if (request == nullptr || cancelled != 0) return -1;
    return request->TakeClaimedResult(*arguments);
}

int AsyncFileRequest::TakeClaimedResult(const volatile AsyncFileResultArguments& outputs) {
    typedef unsigned ResultWord __attribute__((may_alias));
    const volatile AsyncFileRequest& live = *this;
    while (live.operation != 0) FileOperations::Wait(live.operation);
    const bool cancelled = live.cancelRequested != 0;
    volatile ResultWord* const bufferOut = outputs.buffer;
    int answer;
    if (cancelled) {
        if (bufferOut != nullptr) *bufferOut = 0;
        volatile ResultWord* const bytesOut = outputs.bytes;
        if (bytesOut != nullptr) *bytesOut = 0;
        answer = -1;
    } else {
        if (bufferOut != nullptr) {
            const unsigned end = live.cursor;
            const unsigned moved = live.transferredBytes;
            *bufferOut = end - moved;
        }
        volatile ResultWord* const bytesOut = outputs.bytes;
        if (bytesOut != nullptr) *bytesOut = live.transferredBytes;
        answer = 1;
    }
    Release();
    return answer;
}

int AsyncFileService::Cancel(int ticket) {
    unsigned cancelled = 0;
    unsigned claimed = 0;
    unsigned operation = 0;
    ::nfs::thread::SystemMutex::Lock(Lock());
    AsyncFileRequest* const request = Find(ticket);
    if (request != nullptr) {
        volatile AsyncFileRequest& fields = *request;
        cancelled = fields.cancelRequested;
        operation = fields.operation;
        claimed = fields.claimed;
        if (operation != 0 || claimed == 0) fields.cancelRequested = 1;
    }
    ::nfs::thread::SystemMutex::Unlock(Lock());
    if (request == nullptr || cancelled != 0 ||
        static_cast<volatile AsyncFileRequest*>(request)->cancelRequested == 0) return -1;
    if (operation != 0) FileOperations::Cancel(operation);
    else if (claimed == 0) request->Release();
    return 1;
}

void AsyncFileService::Shutdown() {
    if (Table() == nullptr) return;
    for (int index = 0; index < Count(); ++index) {
        AsyncFileRequest* const table = Table();
        Cancel(static_cast<int>(table[index].ticket));
    }
    for (;;) {
        int count = Count();
        if (count <= 0) break;
        AsyncFileRequest* entry = Table();
        bool busy = false;
        do {
            if (entry->operation != 0) busy = true;
            ++entry;
        } while (--count != 0);
        if (!busy) break;
        ::nfs::thread::ServiceTimers();
        THREAD_yield(0);
    }
    Free(Table());
    ::nfs::thread::SystemMutex::Destroy(Lock());
    Table() = nullptr;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x00862731, nfs::file::AsyncFileService::QueueOpen);
NFS_DIAGNOSTIC_CODE(0x00862731, nfs::file::AsyncFileService::QueueOpen);
NFS_BIND_CODE(0x0086279d, nfs::file::AsyncFileService::ReadFile);
NFS_DIAGNOSTIC_CODE(0x0086279d, nfs::file::AsyncFileService::ReadFile);
NFS_BIND_CODE(0x008627f9, nfs::file::AsyncFileService::Read);
NFS_DIAGNOSTIC_CODE(0x008627f9, nfs::file::AsyncFileService::Read);
NFS_BIND_CODE(0x008628cb, nfs::file::AsyncFileService::IsDone);
NFS_DIAGNOSTIC_CODE(0x008628cb, nfs::file::AsyncFileService::IsDone);
NFS_BIND_CODE(0x0086299f, nfs::file::AsyncFileService::Cancel);
NFS_DIAGNOSTIC_CODE(0x0086299f, nfs::file::AsyncFileService::Cancel);

NFS_BIND_CODE(0x0088df0c, nfs::file::async_detail::ClearAsyncFilePoolMutex);
NFS_DIAGNOSTIC_CODE(0x0088df0c, nfs::file::async_detail::ClearAsyncFilePoolMutex);
