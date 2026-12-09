#pragma once

#include <cstddef>

namespace nfs::file {
struct FileHandleRecord;

struct AsyncFileResultArguments {
    int ticket;
    unsigned* buffer;
    unsigned* bytes;
};
static_assert(sizeof(AsyncFileResultArguments) == 0xc);
static_assert(offsetof(AsyncFileResultArguments, buffer) == 4);
static_assert(offsetof(AsyncFileResultArguments, bytes) == 8);

struct AsyncFileRequest {
    using ClientCompletion = void(int ticket);
    enum class BufferMode : unsigned { Borrowed, AllocateAfterSize };

    unsigned ticket;
    AsyncFileRequest* next;
    unsigned transferredBytes;
    unsigned claimed;
    unsigned cancelRequested;
    unsigned ownedBuffer;  // 0: borrowed, 1: allocate after size, otherwise address.
    ClientCompletion* completion;
    unsigned operation;
    FileHandleRecord* file;
    unsigned offset;
    unsigned remaining;  // Allocation flags until the size completion.
    unsigned cursor;

    unsigned Stamp();
    void BeginTransfer(BufferMode mode);
    unsigned Release();
    unsigned Finish();
    int TakeClaimedResult(const volatile AsyncFileResultArguments& outputs);
    unsigned Closed();
    void ReadChunk();
    void SizeDone();
    unsigned Opened();
    unsigned ContinueRead();

    static void CloseCompleted(void* handle, int status, void* request);
    static void ReadChunkCompleted(void* handle, int status, void* request);
    static void SizeCompleted(void* handle, int status, void* request);
    static void OpenCompleted(void* handle, int status, void* request);
    static void ReadCompleted(void* handle, int status, void* request);
};
static_assert(sizeof(AsyncFileRequest) == 0x30);
static_assert(offsetof(AsyncFileRequest, next) == 4);
static_assert(offsetof(AsyncFileRequest, transferredBytes) == 8);
static_assert(offsetof(AsyncFileRequest, claimed) == 0xc);
static_assert(offsetof(AsyncFileRequest, cancelRequested) == 0x10);
static_assert(offsetof(AsyncFileRequest, ownedBuffer) == 0x14);
static_assert(offsetof(AsyncFileRequest, completion) == 0x18);
static_assert(offsetof(AsyncFileRequest, operation) == 0x1c);
static_assert(offsetof(AsyncFileRequest, file) == 0x20);
static_assert(offsetof(AsyncFileRequest, offset) == 0x24);
static_assert(offsetof(AsyncFileRequest, remaining) == 0x28);
static_assert(offsetof(AsyncFileRequest, cursor) == 0x2c);

struct AsyncFileCallbackArguments {
    int ticket;
    AsyncFileRequest::ClientCompletion* callback;
};
static_assert(sizeof(AsyncFileCallbackArguments) == 8);
static_assert(offsetof(AsyncFileCallbackArguments, callback) == 4);

struct AsyncFileRequestQueue {
    AsyncFileRequest* head;
    AsyncFileRequest* tail;
    AsyncFileRequest* Pop();
    unsigned Append(AsyncFileRequest* request);
};
static_assert(sizeof(AsyncFileRequestQueue) == 8);

class AsyncFileService {
public:
    static void CreatePool(int count, unsigned flags);
    static void Shutdown();
    static AsyncFileRequest* Find(int ticket);
    static unsigned QueueOpen(const char* name, unsigned flags);
    static unsigned ReadFile(const char* name, void* buffer, unsigned bytes);
    static unsigned Read(FileHandleRecord* file, int offset, void* buffer, unsigned bytes);
    static void SetCallback(int ticket, AsyncFileRequest::ClientCompletion* callback);
    static void __attribute__((noipa, force_align_arg_pointer)) SetCallbackBorrowed(
        const volatile AsyncFileCallbackArguments* arguments);
    static int IsDone(int ticket);
    // The first out receives the base address, the second the transferred count.
    static int TakeResult(int ticket, unsigned* buffer, unsigned* bytes);
    static int TakeResultBorrowed(const volatile AsyncFileResultArguments* arguments);
    static int Cancel(int ticket);
};
}  // namespace nfs::file
