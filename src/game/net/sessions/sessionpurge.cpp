#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/pending_request.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL Release_7900a0(void* self);
}  // namespace nfs::net



// 0x00793170 -- drop the ring entries that name one handler, under the same
// guard the rest of the ring uses. Eleven callers, all of them screens tearing
// their own callback back out on the way down.
//
// The ring is the one src/game/net/sessions/sessiontable.cpp reads: the list head is
// the two words at +0x30, each node carries `next` at +0x00 and `prev` at
// +0x04, and +0x40 holds a one-entry cache of the node last looked at. The key
// compared here is the node's word at +0x18, and what the callers push into it
// is a code address -- 0x0053D6D0 from 0x0054B680, and so on.
//
// thiscall, two stack words, `ret 0x8`. The second is a byte and the original
// reads it as one (`mov bl,BYTE PTR [esp+0x10]`): nought means "one is
// enough", anything else means "take every match".
//
// The guard is not a critical section taken by hand. 0x007EC1BD and 0x007EC1C8
// are the game's enter and leave on the object at 0x009B441C -- both add four
// to `ecx` and go on to the imported EnterCriticalSection and
// LeaveCriticalSection at 0x008901B8 and 0x008901BC. The slots this body calls
// directly, 0x0089009C and 0x008900A0, are InterlockedIncrement and
// InterlockedDecrement over the counter at 0x009B4438; the same pairing the
// four rings in sessiontable.cpp use.
//
// Two exits, and the difference between them is the whole point of the flag.
// When the cached node names the handler, 0x007900A0 dismisses it, and a nought
// flag stops there -- the ring is not walked at all. A flag that is set falls
// through into the walk, so a handler standing in several entries loses all of
// them.
//
// Dismiss the cached request through Release_7900a0. Removed ring nodes
// release their payload before deallocation, between the same two guards.
//
// The node the walk steps to after a removal is read back out of memory
// (`mov esi,[esi]` at 0x007931F9 over the predecessor), not carried in a
// register from before the two calls: that is the original's order, and the
// two calls stand between the unlink and the read.

namespace nfs::net {

namespace {

// InterlockedIncrement and InterlockedDecrement through the game's own import
// slots, the same way sessiontable.cpp reaches them: the addresses appear on
// both sides and no windows.h enters src/game.
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using InterlockedFn = long NFS_STDCALL(long*);

inline void CountIn(unsigned cell) {
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(cell));
}

inline void CountOut(unsigned cell) {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(cell));
}

using GuardFn = void NFS_THISCALL(void*);
using NodeFn = void NFS_THISCALL(void*);
using ReleaseFn = void* (void*);

// The ring's own guard object and the counter that goes up around every walk.
constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);

inline void Enter() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    CountIn(NFS_LOCATION_ADDRESS(kCounter));
}

inline void Leave() {
    CountOut(NFS_LOCATION_ADDRESS(kCounter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

// The node's own tail and the block going back, in the original's order.
inline void Discard(void* node) {
    ::nfs::net::PendingRequest::ReleasePayload(node);
    ::nfs::memory::runtime::Release(node);
}

}  // namespace

void NFS_THISCALL RemoveByHandler_793170(void* self, unsigned key,
                                         unsigned char every) {
    Enter();

    void* const cached = At<void*>(self, 0x40);
    if (cached != nullptr && At<unsigned>(cached, 0x18) == key) {
        ::nfs::Named<NodeFn>(&::nfs::net::Release_7900a0)(self);
        if (every == 0u) {
            Leave();
            return;
        }
    }

    void* const head = static_cast<unsigned char*>(self) + 0x30;
    void* node = At<void*>(self, 0x30);
    while (node != head) {
        void* step = node;
        if (At<unsigned>(node, 0x18) == key) {
            void* const previous = At<void*>(node, 0x4);
            void* const next = At<void*>(node, 0x0);
            At<void*>(previous, 0x0) = next;
            At<void*>(next, 0x4) = previous;
            Discard(node);
            step = previous;
            if (every == 0u) {
                break;
            }
        }
        node = At<void*>(step, 0x0);
    }

    Leave();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00793170, nfs::net::RemoveByHandler_793170);
NFS_DIAGNOSTIC_CODE(0x00793170, nfs::net::RemoveByHandler_793170);
