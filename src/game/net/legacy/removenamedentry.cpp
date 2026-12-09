#include "game/net/rooms/request_storage.h"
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
void NFS_THISCALL FreeField_790750(void* self);
}  // namespace nfs::net
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str



// Batch 16, part Q.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00460DD0 bStrICmp -- cdecl, two arguments, `ret`.
using StrICmpFn = int(const char* left, const char* right);
// 0x007EC1BD -- thiscall, no stack arguments, `ret`. Steps the guard object on
// by four and hands it to EnterCriticalSection.
using LockFn = void NFS_THISCALL(void* guard);
// 0x007EC1C8 -- the same for LeaveCriticalSection.
using UnlockFn = void NFS_THISCALL(void* guard);
// 0x007956D0 -- thiscall, one stack argument, `ret 4`.
using ForgetFn = int NFS_THISCALL(void* self, void* node);
// 0x00790750 -- thiscall, no stack arguments, `ret`.
using DestroyFn = void NFS_THISCALL(void* node);
// 0x00652B00 -- `jmp 0x007C7250`, and the call site pops one argument.
using FreeFn = void* (void* block);

// KERNEL32 InterlockedIncrement / InterlockedDecrement.
using InterlockedFn = long NFS_STDCALL(long* counter);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00798270 -- take the entry of the given name out of the ring and destroy
// it.
//
// thiscall, one stack argument, `ret 4`. The answer is read by all three
// callers: -20 when the name is missing or empty, 0 when no entry carries it,
// and otherwise whatever 0x007956D0 makes of the entry that was removed.
//
// The ring is the pair at +0x08 and its own address is the sentinel, so a walk
// that comes back to +0x08 has seen everything. An entry carries `next` at
// +0x00, `previous` at +0x04 and its name at +0x0C, and the comparison is
// case-insensitive.
//
// The whole of the search runs under two guards at once -- the critical
// section behind 0x009B441C and the counter at 0x009B4438 -- and both are
// released on every one of the three ways out, which is why the two returns
// below repeat them rather than sharing an exit.
// ---------------------------------------------------------------------------
int NFS_THISCALL RemoveNamedEntry_798270(void* self, const char* name) {
    if (name == nullptr || *name == '\0') {
        return -20;
    }

    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));

    void* const sentinel = &At<void*>(self, 8);
    void* node = At<void*>(self, 8);
    while (node != sentinel) {
        if (::nfs::Named<StrICmpFn>(&::nfs::str::CompareNoCase)(
                name, &At<const char>(node, 0xc)) == 0) {
            void* const next = At<void*>(node, 0x00);
            void* const previous = At<void*>(node, 0x04);
            At<void*>(previous, 0x00) = next;
            At<void*>(next, 0x04) = previous;
            break;
        }
        node = At<void*>(node, 0x00);
    }

    if (node == sentinel) {
        ((&::nfs::platform::InterlockedDecrement))(
            reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
        ::nfs::thread::SystemMutex::Unlock(
            reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
        return 0;
    }

    const int answer = ::nfs::CodeAt<ForgetFn>(0x007956d0u)(self, node);
    if (node != nullptr) {
        ::nfs::Named<DestroyFn>(&::nfs::net::FreeField_790750)(node);
        ::nfs::memory::runtime::Release(node);
    }

    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00798270, nfs::net::RemoveNamedEntry_798270);
NFS_DIAGNOSTIC_CODE(0x00798270, nfs::net::RemoveNamedEntry_798270);
