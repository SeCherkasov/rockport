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
int NFS_THISCALL Invite_795ff0(void* self, int place, char* table, void* third, void* fourth);
}  // namespace nfs::net



// LockedInvite, EA library unit 01.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007985E0, 80 bytes. Invite (0x00795FF0, thiscall, `ret 0x10`) under
// both locks: the mutex at 0x009B441C (0x007EC1BD / 0x007EC1C8, thiscall)
// around the critical section 0x009B4438 (EnterCriticalSection 0x0089009C,
// LeaveCriticalSection 0x008900A0). Thiscall, `ret 0x10`; answers Invite's
// answer.
using Lock7985e0Fn = void NFS_THISCALL(void* self);
using Section7985e0Fn = void NFS_STDCALL(void* section);
using Invite7985e0Fn = int NFS_THISCALL(void* self, int place, char* table,
                                        void* third, void* fourth);

int NFS_THISCALL LockedInvite_7985e0(void* self, int place, char* table,
                                     void* third, void* fourth) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    void* const section = reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(section);
    const int answer = ::nfs::Named<Invite7985e0Fn>(&::nfs::net::Invite_795ff0)(
        self, place, table, third, fourth);
    ::nfs::platform::InterlockedDecrement(section);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007985e0, nfs::net::LockedInvite_7985e0);
NFS_DIAGNOSTIC_CODE(0x007985e0, nfs::net::LockedInvite_7985e0);
