#include "game/net/rooms/request_storage.h"
#include "game/string/string.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// QueuePersona, EA library unit 01.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);

}  // namespace
// 0x0083C880: cdecl, four words -- puts a named string into a text.
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.
// 0x00793340: thiscall, `ret 0x1c` -- queues a request.

// 0x00798F10, 194 bytes. Queues a 'perc' request under the lock 0x009B441C
// / counter 0x009B4438 unless a name is already held (byte +0x00, then
// -1): keeps up to 15 characters of the name at +0x00 (bStrNCpy), formats
// it with 'PERS' (0x008B6D40) into a zeroed 0x40-byte text (0x0083C880) and
// queues it with the answer callback 0x00796C20, the object as context and
// the second and third words passed on. Answers what the queue answered.
// Thiscall, `ret 0xc`.
int NFS_THISCALL QueuePersona_798f10(char* self, const char* name,
                                     int first, int second) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    if (self[0] != 0) {
        ::nfs::platform::InterlockedDecrement(counter);
        ::nfs::thread::SystemMutex::Unlock(mutex);
        return -1;
    }
    ::nfs::str::CopyN(self, name, 0xf);
    alignas(4) char text[0x40];
    text[0] = 0;
    ::nfs::FillWords(text + 1, 0u, 0xfu);
    text[0x3d] = 0;
    text[0x3e] = 0;
    text[0x3f] = 0;
    ::nfs::net::PutEscapedParameter(
        text, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D40)), name);
    const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(
        ::nfs::net::LobbyCore::Global(), 0x63706572u, text,
        CodeAddress(0x00796c20u), self, static_cast<unsigned>(first), static_cast<unsigned>(second), 0);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00798f10, nfs::net::QueuePersona_798f10);
NFS_DIAGNOSTIC_CODE(0x00798f10, nfs::net::QueuePersona_798f10);
