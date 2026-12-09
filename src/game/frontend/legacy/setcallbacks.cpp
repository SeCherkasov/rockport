#include "game/net/rooms/request_storage.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SetCallbacks, EA library unit 00.


namespace nfs::sweep13 {

namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

void* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<unsigned char*>(self) + offset;
}

// 0x0089009C / 0x008900A0: the game's InterlockedIncrement/Decrement import
// slots, already identified by address in net/sessiontable.cpp and
// net/lobby.cpp.
using InterlockedFn = long NFS_STDCALL(long*);
void CountIn(unsigned cell) {
    ((&::nfs::platform::InterlockedIncrement))(reinterpret_cast<long*>(cell));
}
void CountOut(unsigned cell) {
    ((&::nfs::platform::InterlockedDecrement))(reinterpret_cast<long*>(cell));
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00790970. Stores a callback pointer and its context argument (self+0x14,
// self+0x18) under the lock at 0x009B441C, bumping a refcount at 0x009B4438
// (InterlockedIncrement/Decrement) across the whole body. If a callback was
// given, fires it with `(1, &self[0x1C], context)` unless self+0x1C's dword
// reads as -1, and again with `(2, nullptr, context)` if self+0xC and the
// (re-read) callback are both still non-null. Both notification calls clean
// their own three-argument stack in the original (`add esp,0xc` at the call
// site, not inside the callee), so the callback type is plain cdecl, not
// stdcall.
void* NFS_THISCALL SetCallbacks_790970(void* self, void* callback, void* context) {
    auto* const lobby = static_cast<::nfs::frontend::LobbyGameSessions*>(self);
    using NotifyFn = void(unsigned, void*, void*);
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    CountIn(NFS_AT(lobbyRequestCounter));
    lobby->field_14 = callback;
    lobby->field_18 = context;
    if (callback != nullptr) {
        if (At<int>(self, 0x1cu) != -1) {
            reinterpret_cast<NotifyFn*>(callback)(1u, Bytes(self, 0x1cu), context);
        }
        if (lobby->field_c != nullptr) {
            void* const fn2 = lobby->field_14;
            if (fn2 != nullptr) {
                void* const arg2 = lobby->field_18;
                reinterpret_cast<NotifyFn*>(fn2)(2u, nullptr, arg2);
            }
        }
    }
    CountOut(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    return self;
}

}  // namespace nfs::sweep13

NFS_BIND_CODE(0x00790970, nfs::sweep13::SetCallbacks_790970);
NFS_DIAGNOSTIC_CODE(0x00790970, nfs::sweep13::SetCallbacks_790970);
