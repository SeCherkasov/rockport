#include "game/file/async/async_file_internal.h"
#include "game/file/original_data/objects.h"
#include "game/file/async/file_requests.h"
#include "core/hook.h"

namespace nfs::file {
using namespace async_detail;

// FileOperations publishes its handle and status alongside the request.
// These stages read the authoritative result from the request's operation.
void AsyncFileRequest::CloseCompleted(void*, int, void* request) {
    static_cast<AsyncFileRequest*>(request)->Closed();
}
void AsyncFileRequest::ReadChunkCompleted(void*, int, void* request) {
    static_cast<AsyncFileRequest*>(request)->ReadChunk();
}
void AsyncFileRequest::SizeCompleted(void*, int, void* request) {
    static_cast<AsyncFileRequest*>(request)->SizeDone();
}
void AsyncFileRequest::OpenCompleted(void*, int, void* request) {
    static_cast<AsyncFileRequest*>(request)->Opened();
}
void AsyncFileRequest::ReadCompleted(void*, int, void* request) {
    static_cast<AsyncFileRequest*>(request)->ContinueRead();
}

unsigned AsyncFileRequest::Closed() {
    FileOperations::Complete(operation);
    return Finish();
}

unsigned AsyncFileRequest::ContinueRead() {
    const unsigned moved = static_cast<unsigned>(FileOperations::Complete(operation));
    cursor += moved;
    transferredBytes += moved;
    const unsigned destination = cursor;
    if (moved < Chunk() || cancelRequested != 0) return Finish();
    offset += moved;
    remaining -= moved;
    unsigned bytes = remaining;
    const unsigned chunk = Chunk();
    if (bytes > chunk) bytes = chunk;
    operation = FileRequests::Read(file, offset, reinterpret_cast<void*>(destination),
                                   bytes, 0x63, reinterpret_cast<unsigned>(this));
    if (operation == 0) return 0;
    return RegisterCompletionReply(operation, &ReadCompleted);
}

unsigned AsyncFileRequest::Opened() {
    auto* const backend = reinterpret_cast<FileHandleRecord*>(
        static_cast<unsigned>(FileOperations::Complete(operation)));
    file = backend;
    if (backend == nullptr) return Finish();
    FileOperation::Completion* callback;
    if (cancelRequested != 0) {
        operation = FileRequests::Close(backend, 0x63, reinterpret_cast<unsigned>(this));
        callback = &CloseCompleted;
    } else if (ownedBuffer == 0) {
        unsigned bytes = remaining;
        const unsigned chunk = Chunk();
        if (bytes > chunk) bytes = chunk;
        operation = FileRequests::Read(backend, offset, reinterpret_cast<void*>(cursor),
                                       bytes, 0x63, reinterpret_cast<unsigned>(this));
        callback = &ReadChunkCompleted;
    } else {
        operation = FileRequests::Size(backend, 0x63, reinterpret_cast<unsigned>(this));
        callback = &SizeCompleted;
    }
    if (operation == 0) return 0;
    return RegisterCompletionReply(operation, callback);
}

void AsyncFileRequest::ReadChunk() {
    const unsigned moved = static_cast<unsigned>(FileOperations::Complete(operation));
    cursor += moved;
    transferredBytes += moved;
    const unsigned destination = cursor;
    unsigned request;
    FileOperation::Completion* callback;
    if (moved >= Chunk() && cancelRequested == 0) {
        offset += moved;
        remaining -= moved;
        unsigned bytes = remaining;
        const unsigned chunk = Chunk();
        if (bytes > chunk) bytes = chunk;
        request = FileRequests::Read(file, offset, reinterpret_cast<void*>(destination),
                                     bytes, 0x63, reinterpret_cast<unsigned>(this));
        callback = &ReadChunkCompleted;
    } else {
        request = FileRequests::Close(file, 0x63, reinterpret_cast<unsigned>(this));
        callback = &CloseCompleted;
    }
    operation = request;
    if (operation != 0) FileOperations::OnDone(operation, callback);
}

void AsyncFileRequest::SizeDone() {
    const unsigned size = static_cast<unsigned>(FileOperations::Complete(operation));
    unsigned request;
    FileOperation::Completion* callback;
    if (cancelRequested != 0) {
        request = FileRequests::Close(file, 0x63, reinterpret_cast<unsigned>(this));
        callback = &CloseCompleted;
    } else {
        const unsigned flags = remaining;
        remaining = size;
        AllocationNote notes[5];
        Notes(notes, 0x13f, NFS_AT_INT(rdata_008C81AC), flags);
        void* const buffer = Allocate(size, notes);
        ownedBuffer = reinterpret_cast<unsigned>(buffer);
        cursor = reinterpret_cast<unsigned>(buffer);
        unsigned bytes = remaining;
        const unsigned chunk = Chunk();
        if (bytes > chunk) bytes = chunk;
        request = FileRequests::Read(file, offset, buffer, bytes, 0x63,
                                     reinterpret_cast<unsigned>(this));
        callback = &ReadChunkCompleted;
    }
    operation = request;
    if (operation != 0) FileOperations::OnDone(operation, callback);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x008623a8, nfs::file::AsyncFileRequest::ReadChunkCompleted);
NFS_DIAGNOSTIC_CODE(0x008623a8, nfs::file::AsyncFileRequest::ReadChunkCompleted);
NFS_BIND_CODE(0x00862432, nfs::file::AsyncFileRequest::SizeCompleted);
NFS_DIAGNOSTIC_CODE(0x00862432, nfs::file::AsyncFileRequest::SizeCompleted);
