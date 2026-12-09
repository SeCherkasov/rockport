#include "game/net/rooms/request_storage.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// The locked entry to LobbyGameSessions::PublishDetails (net/sessiondetails.cpp):
// the ring guard at 0x009B441C and the walk counter at 0x009B4438 that
// net/sessionpurge.cpp holds around its own walks.

namespace nfs::net {

// 0x007EC1BD and 0x007EC1C8, EnterLockAt4 and SystemMutex::Unlock
// (msvc/locks.cpp): thiscall, no stack words.
using Guard799fe0Fn = void NFS_THISCALL(void* guard);

// Import slots 0x0089009C and 0x008900A0: InterlockedIncrement and
// InterlockedDecrement, stdcall, one word.
using Interlocked799fe0Fn = long NFS_STDCALL(long* cell);

// 0x00798800, LobbyGameSessions::PublishDetails: thiscall, one stack word.

// 0x00799FE0, 55 bytes. Inside the guard and the counter, the details are
// published unforced (0x00798800 with 0, answer dropped); the guard is left
// by a tail jump. Thiscall, no stack words.
void NFS_THISCALL PublishLocked_799fe0(void* self) {
    ::nfs::thread::SystemMutex::Lock(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
    static_cast<::nfs::frontend::LobbyGameSessions*>(self)->PublishDetails(0u);
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
    ::nfs::thread::SystemMutex::Unlock(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00799fe0, nfs::net::PublishLocked_799fe0);
NFS_DIAGNOSTIC_CODE(0x00799fe0, nfs::net::PublishLocked_799fe0);
