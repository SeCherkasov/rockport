#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Queueing a read request on a sound stream. The request arrives in esi and
// the stream in edi, which no calling convention says, so the entry is a
// TAKE thunk.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x004B26B0, 72 bytes (queuerequest). Marks the request pending (+0x04 = 1)
// with no successor (+0x0C = 0), then under the stream's lock at +0x04
// appends it to the stream's list: an empty list (tail at +0x70 zero) gets it
// as head (+0x68), current (+0x6C) and tail, with no predecessor at +0x08;
// otherwise the old tail becomes its predecessor and points at it. The lock
// is left by the original's tail jump. Request in esi, stream in edi, no
// stack words, cdecl, bare `ret`, no answer.
using Lock4b26b0Fn = void NFS_THISCALL(void* lock);

void QueueRequest_4b26b0Body(void* request, void* stream) {
    unsigned char* const lock = static_cast<unsigned char*>(stream) + 0x4;
    At<unsigned>(request, 0x4) = 1;
    At<void*>(request, 0xc) = nullptr;
    ::nfs::thread::SystemMutex::Lock(lock);
    void* const tail = At<void*>(stream, 0x70);
    if (tail == nullptr) {
        At<void*>(request, 0x8) = nullptr;
        At<void*>(stream, 0x68) = request;
        At<void*>(stream, 0x6c) = request;
        At<void*>(stream, 0x70) = request;
    } else {
        At<void*>(request, 0x8) = tail;
        At<void*>(At<void*>(stream, 0x70), 0xc) = request;
        At<void*>(stream, 0x70) = request;
    }
    ::nfs::thread::SystemMutex::Unlock(lock);
}

}  // namespace

NFS_TAKE_ESI_EDI_CDECL(0, QueueRequest_4b26b0, (), QueueRequest_4b26b0Body)

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b26b0, nfs::audio::QueueRequest_4b26b0);
NFS_DIAGNOSTIC_CODE(0x004b26b0, nfs::audio::QueueRequest_4b26b0);
