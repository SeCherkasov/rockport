#include "game/net/rooms/request_storage.h"
#include "game/thread/system_mutex.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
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
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// FindUser, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);
// 0x00460D20 bStrCmp: cdecl, two words.
using Compare7906b0Fn = int(const char* left, const char* right);

}  // namespace
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.

// 0x00840C60: cdecl, two words -- the channel's record of a tag, or null.
using Record796520Fn = void*(void* channel, unsigned tag);

// 0x007995D0, 212 bytes. Finds a user by name under the lock 0x009B441C /
// counter 0x009B4438. Our own name ([0x0091CF90]+0x134, 0x0056E340)
// answers the lobby channel's 'self' record (0x00840C60), or null without
// a channel, found after the lock is dropped; otherwise the first node of
// the ring at +0x00 whose name (+0x10) matches and whose +0x24C is zero
// answers its +0x08, and none answers null. Thiscall, `ret 0x4`.
void* NFS_THISCALL FindUser_7995d0(void* self, const char* name) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    char* found = nullptr;
    char* const member = Global<char*>(NFS_AT(bss_0091CF90)) + 0x134;
    if (::nfs::Named<Compare7906b0Fn>(&::nfs::str::Compare)(
            name, ::nfs::frontend::SelectedIdentityStorage(member)) ==
        0) {
        ::nfs::platform::InterlockedDecrement(counter);
        ::nfs::thread::SystemMutex::Unlock(mutex);
        if (At<void*>(::nfs::net::LobbyCore::Global(), 0x38) ==
            nullptr) {
            return nullptr;
        }
        return ::nfs::Named<Record796520Fn>(&::nfs::net::FieldForTag_840c60)(
            At<void*>(::nfs::net::LobbyCore::Global(), 0x38),
            0x73656c66u);
    }
    for (char* node = At<char*>(self, 0x0); node != self;
         node = At<char*>(node, 0x0)) {
        if (::nfs::Named<Compare7906b0Fn>(&::nfs::str::Compare)(node + 0x10,
                                                        name) == 0 &&
            At<int>(node, 0x24c) == 0) {
            found = node + 0x08;
            break;
        }
    }
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return found;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007995d0, nfs::net::FindUser_7995d0);
NFS_DIAGNOSTIC_CODE(0x007995d0, nfs::net::FindUser_7995d0);
