#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/rooms/lobbycore.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL FreeField_790750(void* self);
void NFS_THISCALL Remove_78fd60(void* self, void* first, void* second);
}  // namespace nfs::net



// DrainNodeList, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00795880 -- thiscall, no stack arguments, `ret`.
using QuiesceFn = void NFS_THISCALL(void* self);
// 0x007958F0 -- thiscall, three stack arguments, `ret 0xC`.
using ServiceNodeFn = int NFS_THISCALL(void* self, void* payload, void* token,
                                       int flag);
// 0x00790750 -- thiscall, no stack arguments, `ret`; fifteen bytes, the node's
// own destructor.
using NodeDtorFn = void NFS_THISCALL(void* node);
// 0x00652B00 -- `jmp 0x007C7250`, the free that matches the pool this list
// allocates from. cdecl, one argument.
using FreeFn = void* (void* block);
// 0x0078FD60 -- thiscall, two stack arguments, `ret 8`.
using UnregisterFn = void NFS_THISCALL(void* self, void* callback, void* owner);
// 0x00794F80 -- cdecl, no arguments, `ret`; answers the device record.
// 0x007EC1BD / 0x007EC1C8 -- `add ecx,4; push ecx; call [Enter|Leave]
// CriticalSection; ret`. thiscall, no stack arguments.
using GuardFn = void NFS_THISCALL(void* self);
using InterlockedFn = long NFS_STDCALL(volatile long* counter);

}  // namespace

// ---------------------------------------------------------------------------
// 0x007983D0 -- drain the node list at +0x10, unhook the callback, drop the
// device, and clear the four words that are left.
//
// thiscall, no stack arguments, `ret`. The list is circular through its head at
// +0x10, `next` first and `prev` at +4, and every pass starts again from the
// head rather than walking: `mov esi,[ebp+0]` at the bottom re-reads the head's
// next. A node that 0x007958F0 accepts (a non-negative answer) is left where it
// is -- that call is what takes it off the list -- and a node it refuses is
// unlinked, destroyed and freed here.
//
// Each pass is bracketed twice: the critical section behind 0x009B441C (the
// two eleven-byte stubs add four to the object and hand it to
// Enter/LeaveCriticalSection) and the counter at 0x009B4438, raised with
// InterlockedIncrement and lowered with InterlockedDecrement.
//
// The unlink reads the head's next rather than esi. They are the same pointer
// on every pass, because esi was loaded from the head, and the original spends
// an instruction proving it rather than keeping the value.
// ---------------------------------------------------------------------------
void NFS_THISCALL DrainNodeList_7983d0(void* self) {
    ::nfs::CodeAt<QuiesceFn>(0x00795880u)(self);

    void* head = static_cast<unsigned char*>(self) + 0x10;
    void* node = At<void*>(self, 0x10);
    if (node != head) {
        do {
            void* token = At<void*>(node, 0x08);
            ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
            ((&::nfs::platform::InterlockedIncrement))(
                reinterpret_cast<volatile long*>(NFS_AT(lobbyRequestCounter)));
            const int answer = ::nfs::CodeAt<ServiceNodeFn>(0x007958f0u)(
                self, static_cast<unsigned char*>(node) + 0x0c, token, 1);
            ((&::nfs::platform::InterlockedDecrement))(
                reinterpret_cast<volatile long*>(NFS_AT(lobbyRequestCounter)));
            ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
            if (answer < 0) {
                void* dead = *reinterpret_cast<void**>(head);
                void* next = At<void*>(dead, 0x00);
                void* prev = At<void*>(dead, 0x04);
                At<void*>(prev, 0x00) = next;
                At<void*>(next, 0x04) = prev;
                ::nfs::Named<NodeDtorFn>(&::nfs::net::FreeField_790750)(node);
                ::nfs::memory::runtime::Release(node);
            }
            node = *reinterpret_cast<void**>(head);
        } while (node != head);
    }

    ::nfs::Named<UnregisterFn>(&::nfs::net::Remove_78fd60)(
        reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()),
        CodeAddress<void*>(0x007959b0u), self);

    const auto device = &::nfs::net::LobbyCore::Global;
    if (At<void*>(device(), 0x38) != nullptr) {
        ::nfs::net::SessionRequestQueue::RegisterHandler(
            static_cast<::nfs::net::SessionRequestQueue*>(At<void*>(device(), 0x38)),
            1u, 0u, 0u);
    }

    At<void*>(self, 0x04) = nullptr;
    At<void*>(self, 0x00) = nullptr;
    static_cast<::nfs::copy::Bss_009B9418*>(self)->field_18 = 0u;
    static_cast<::nfs::copy::Bss_009B9418*>(self)->field_1C = 0u;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007983d0, nfs::net::DrainNodeList_7983d0);
NFS_DIAGNOSTIC_CODE(0x007983d0, nfs::net::DrainNodeList_7983d0);
