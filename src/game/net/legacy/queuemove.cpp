#include "core/original_data/shared/text_tokens.h"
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



// QueueMove, EA library unit 01.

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

// 0x00798E00, 183 bytes. Queues a 'move' ('evom') request under the lock
// 0x009B441C / counter 0x009B4438: into a zeroed 0x60-byte text formats
// the name ('NAME', 0x008B4CBC) when given and then the password ('PASS',
// 0x008B6D24) when given (0x0083C880 each); the answer callback is
// 0x007965E0 with the object as context and the third and fourth words
// passed on. Answers what the queue answered. Thiscall, `ret 0x10`.
int NFS_THISCALL QueueMove_798e00(void* self, const char* name,
                                  const char* password, int first,
                                  int second) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    alignas(4) char text[0x60];
    text[0] = 0;
    ::nfs::FillWords(text + 1, 0u, 0x17u);
    text[0x5d] = 0;
    text[0x5e] = 0;
    text[0x5f] = 0;
    if (name != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, 0x60, reinterpret_cast<const char*>(NFS_AT(nameFieldToken)), name);
        if (password != nullptr) {
            ::nfs::net::PutEscapedParameter(
                text, 0x60, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D24)),
                password);
        }
    }
    const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(
        ::nfs::net::LobbyCore::Global(), 0x6d6f7665u, text,
        CodeAddress(0x007965e0u), self, static_cast<unsigned>(first), static_cast<unsigned>(second), 0);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00798e00, nfs::net::QueueMove_798e00);
NFS_DIAGNOSTIC_CODE(0x00798e00, nfs::net::QueueMove_798e00);
