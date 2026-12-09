#include "game/net/rooms/request_storage.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Flush_795880(void* self);
}  // namespace nfs::net



// Two more bodies under the session guard, beside the locked readers in
// net/sessionfields.cpp (LockedElementAt_7908d0, LockedFind_790920).

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007EC1BD (RealSystem::Mutex::Lock) and 0x007EC1C8: thiscall, bare
// `ret`, on the mutex at 0x009B441C.
using Mutex793850Fn = void NFS_THISCALL(void* mutex);
// The import slots 0x0089009C and 0x008900A0: stdcall, one word.
using Interlocked793850Fn = long NFS_STDCALL(long volatile* counter);
// 0x007907D0, NamedWordAt (ours, net/sessionfields.cpp): thiscall,
// `ret 0x4`.
using Word793850Fn = unsigned NFS_THISCALL(void* self, unsigned index);

}  // namespace

// 0x00793850, 65 bytes. The word 0x007907D0 answers for the stack word,
// read under the guard: the mutex at 0x009B441C locked, the counter at
// 0x009B4438 through the import slot 0x0089009C; after the read the
// counter through 0x008900A0 and the mutex unlocked. thiscall, one stack
// word, `ret 0x4`, the word in eax.
unsigned NFS_THISCALL LockedWordAt_793850(void* self, unsigned index) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long volatile* const counter =
        reinterpret_cast<long volatile*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    const unsigned word =
        ::nfs::CodeAt<Word793850Fn>(0x007907d0u)(self, index);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return word;
}

// 0x00795880, Flush (ours, net/queuemessage.cpp): thiscall, bare `ret`,
// the kept answer.
using Flush798340Fn = int NFS_THISCALL(void* self);

// 0x00798340, 58 bytes. The flush 0x00795880 of `this`, under the same
// guard as 0x00793850 above. thiscall, bare `ret`, the flush's answer.
int NFS_THISCALL LockedFlush_798340(void* self) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long volatile* const counter =
        reinterpret_cast<long volatile*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    const int answer = ::nfs::Named<Flush798340Fn>(&::nfs::net::Flush_795880)(self);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00793850, nfs::net::LockedWordAt_793850);
NFS_DIAGNOSTIC_CODE(0x00793850, nfs::net::LockedWordAt_793850);
NFS_BIND_CODE(0x00798340, nfs::net::LockedFlush_798340);
NFS_DIAGNOSTIC_CODE(0x00798340, nfs::net::LockedFlush_798340);
