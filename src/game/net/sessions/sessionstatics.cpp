#include "game/net/rooms/request_storage.h"
#include "game/thread/system_mutex.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// Static initialisers of two objects read throughout net/session.cpp
// (0x009B42B8, 0x009B441C).

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007EC196 -- clears 0x1C bytes of the object in ecx through
// 0x007F0DF9 and answers it; no stack words, bare `ret`.
using Clear88d970Fn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x0088D970, 32 bytes. 0x009B42B8 cleared through 0x007EC196, the word
// after it (+0x1C, 0x009B42D4) zeroed, teardown 0x0088EF50 registered.
// Cdecl, bare `ret`, answers atexit's word.
int Initialise_88d970() {
    ::nfs::Named<Clear88d970Fn>(&::nfs::thread::SystemMutex::ClearStorage)(
        reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    NFS_OBJ(bss_009B42D4) = 0u;
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088ef50u));
}

// 0x0088D9A0, 32 bytes. The same for 0x009B441C (+0x1C at 0x009B4438),
// teardown 0x0088EF60. Cdecl, bare `ret`, answers atexit's word.
int Initialise_88d9a0() {
    ::nfs::Named<Clear88d970Fn>(&::nfs::thread::SystemMutex::ClearStorage)(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    NFS_OBJ(lobbyRequestCounter, .activeRequests) = 0;
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088ef60u));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0088d970, nfs::net::Initialise_88d970);
NFS_DIAGNOSTIC_CODE(0x0088d970, nfs::net::Initialise_88d970);
NFS_BIND_CODE(0x0088d9a0, nfs::net::Initialise_88d9a0);
NFS_DIAGNOSTIC_CODE(0x0088d9a0, nfs::net::Initialise_88d9a0);
