#include "game/net/rooms/request_storage.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/rooms/lobbycore.h"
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



// QueueUser, EA library unit 01.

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

// 0x00796DA0, 156 bytes. Under the pair 0x009B441C / 0x009B4438 queues a
// 'user' request: a zeroed 0x80-byte text with the string field "PERS"
// (0x008B6D40) set to the name, handed with the callback 0x00794FF0, the
// object as context and the last two words to 0x00793340 on the lobby.
// The first word is not read. Answers what the queue answered. Thiscall,
// `ret 0x10`.
int NFS_THISCALL QueueUser_796da0(void* self, int /*unused*/,
                                  const char* name, int first,
                                  int second) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    alignas(4) char text[0x80];
    text[0] = 0;
    ::nfs::FillWords(text + 1, 0u, 0x1fu);
    text[0x7d] = 0;
    text[0x7e] = 0;
    text[0x7f] = 0;
    ::nfs::net::PutEscapedParameter(
        text, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D40)), name);
    char* const lobby = reinterpret_cast<char*>(::nfs::net::LobbyCore::Global());
    const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(lobby,
        0x75736572u, text, reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest),
        self, static_cast<unsigned>(first), static_cast<unsigned>(second), 0);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00796da0, nfs::net::QueueUser_796da0);
NFS_DIAGNOSTIC_CODE(0x00796da0, nfs::net::QueueUser_796da0);
