#include "game/file/async/async_file_internal.h"

namespace nfs::file::async_detail {
// These old entries forward the otherwise unspecified EAX from void callees.
// Keep that physical reply without inventing a C++ return type for the callee.
unsigned UnlockReply() {
    void* mutex = Lock();
    unsigned answer;
    auto* const function = &::nfs::thread::SystemMutex::UnlockNative;
    asm volatile("call *%[function]" : "=a"(answer), "+c"(mutex)
        : [function] "r"(function) : "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
unsigned CallbackReply(AsyncFileRequest::ClientCompletion* callback, unsigned ticket) {
    unsigned answer;
    asm volatile("push %[ticket]\n\tcall *%[callback]\n\tadd $4, %%esp"
        : "=a"(answer) : [ticket] "r"(ticket), [callback] "r"(callback)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
unsigned RegisterCompletionReply(unsigned operation, FileOperation::Completion* callback) {
    unsigned answer;
    auto* const function = &FileOperations::OnDone;
    asm volatile("push %[callback]\n\tpush %[operation]\n\tcall *%[function]\n\tadd $8, %%esp"
        : "=a"(answer)
        : [operation] "r"(operation), [callback] "r"(callback), [function] "r"(function)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
}  // namespace nfs::file::async_detail

namespace nfs::file {
using namespace async_detail;
AsyncFileRequest* AsyncFileRequestQueue::Pop() {
    ::nfs::thread::SystemMutex::Lock(Lock());
    AsyncFileRequest* const request = head;
    if (request != nullptr) head = request->next;
    ::nfs::thread::SystemMutex::Unlock(Lock());
    return request;
}
unsigned AsyncFileRequestQueue::Append(AsyncFileRequest* request) {
    ::nfs::thread::SystemMutex::Lock(Lock());
    if (head == nullptr) head = request;
    else tail->next = request;
    tail = request;
    request->next = nullptr;
    return UnlockReply();
}
unsigned AsyncFileRequest::Stamp() {
    unsigned& serial = PoolState().ticketSerial;
    serial += 0x100;
    if (serial == 0) serial = 0x100;
    const unsigned stamped = (ticket & 0xff) | serial;
    ticket = stamped;
    return stamped;
}
void AsyncFileRequest::BeginTransfer(BufferMode mode) {
    Stamp();
    transferredBytes = 0;
    claimed = 0;
    cancelRequested = 0;
    ownedBuffer = static_cast<unsigned>(mode);
    completion = nullptr;
}
unsigned AsyncFileRequest::Release() {
    if (cancelRequested != 0) {
        const unsigned buffer = ownedBuffer;
        if (buffer > 1) Free(reinterpret_cast<void*>(buffer));
    }
    ticket &= 0xff;
    operation = 0;
    return FreeQueue().Append(this);
}
unsigned AsyncFileRequest::Finish() {
    ::nfs::thread::SystemMutex::Lock(Lock());
    auto* const callback = completion;
    const unsigned cancelled = cancelRequested;
    const unsigned taken = claimed;
    operation = 0;
    const unsigned unlocked = UnlockReply();
    if (cancelled != 0) {
        if (taken == 0) return Release();
        return unlocked;
    }
    if (callback == nullptr) return unlocked;
    return CallbackReply(callback, ticket);
}
}  // namespace nfs::file
