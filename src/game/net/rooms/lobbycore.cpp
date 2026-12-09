#include "game/net/rooms/request_storage.h"
#include "game/containers/linked_list.h"
#include "game/array/element_lifetime.h"
#include "game/thread/system_mutex.h"
#include "game/net/rooms/lobbycore.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL LobbyCore_Reset(void* self);
void NFS_THISCALL DrainPendingRequests(void* self);

}  // namespace nfs::net



// LobbyCore teardown (LobbyCore::Reset is net/registryreset.cpp).

namespace nfs::net {

namespace {

__attribute__((noipa, force_align_arg_pointer))
void TeardownLobby(LobbyCore* self);

LobbyCore* LobbyStorage() {
    return reinterpret_cast<LobbyCore*>(NFS_AT(bss_009B57D8));
}

void NFS_THISCALL ClearLobbyRing(void* ring) {
    static_cast<containers::RingLinks*>(ring)->ClearRuntimeNodes();
}

}  // namespace

LobbyCore* LobbyCore::Global() {
    auto* const lobby = LobbyStorage();
    auto* const guard = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009B584C));
    const auto* const guardByte = reinterpret_cast<volatile unsigned char*>(guard);
    if ((*guardByte & 1u) == 0u) {
        *guard = *guard | 1u;
        Construct(lobby);
        runtime::ExitRegistry::RegisterCallback(&DestroyGlobal);
    }

    *reinterpret_cast<LobbyCore* volatile*>(NFS_AT(bss_009B41C4)) = lobby;
    return lobby;
}

void LobbyCore::DestroyGlobal() {
    // This callback uses the storage directly and must never run the guard.
    TeardownLobby(LobbyStorage());
}

// 0x007947F0, 99 bytes. Destructor body: the lobby is reset (0x00793460),
// the global mutex at 0x009B441C destroyed, the member at +0x30 torn down
// (0x00792610) and the six 8-byte elements at +0x00 destroyed backwards
// with 0x007925E0. The EH frame (state 1, then -1 before the last call)
// only unwinds. Thiscall, bare `ret`; nothing calls it directly.
namespace {

void TeardownLobby(LobbyCore* self) {
    LobbyCore_Reset(self);
    ::nfs::thread::SystemMutex::Destroy(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    DrainPendingRequests(&self->links_30);
    array::DestroyElements(self->links_00, sizeof self->links_00[0],
                          sizeof self->links_00 / sizeof self->links_00[0],
                          &ClearLobbyRing);
}

}  // namespace

void NFS_THISCALL LobbyCore::Destroy(LobbyCore* self) {
    TeardownLobby(self);
}

SessionRequestQueue* NFS_THISCALL LobbyCore::RequestQueue(const LobbyCore* self) {
    return static_cast<SessionRequestQueue*>(self->field_38);
}

// Native loads both incoming words before publishing either member, then
// returns the complete callback pointer through EAX and consumes both words.
LobbyCore::LoginCancel* NFS_THISCALL LobbyCore::SetLoginCancellation(
    LobbyCore*, LoginCancel*, void*) {
    asm volatile("movl 4(%%esp), %%eax\n\t"
                 "movl 8(%%esp), %%edx\n\t"
                 "movl %%eax, %c[callback](%%ecx)\n\t"
                 "movl %%edx, %c[context](%%ecx)\n\tret $8"
                 :
                 : [callback] "i"(offsetof(LobbyCore, loginCancel)),
                   [context] "i"(offsetof(LobbyCore, loginCancelContext))
                 : "memory");
    __builtin_unreachable();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007947F0, nfs::net::LobbyCore::Destroy);
NFS_DIAGNOSTIC_CODE(0x007947F0, nfs::net::LobbyCore::Destroy);
NFS_BIND_CODE(0x00794f80, nfs::net::LobbyCore::Global);
NFS_DIAGNOSTIC_CODE(0x00794f80, nfs::net::LobbyCore::Global);
NFS_BIND_CODE(0x0088f020, nfs::net::LobbyCore::DestroyGlobal);
NFS_DIAGNOSTIC_CODE(0x0088f020, nfs::net::LobbyCore::DestroyGlobal);

NFS_BIND_CODE(0x0078b720, nfs::net::LobbyCore::RequestQueue);
NFS_DIAGNOSTIC_CODE(0x0078b720, nfs::net::LobbyCore::RequestQueue);

NFS_BIND_CODE(0x0078b6e0, nfs::net::LobbyCore::SetLoginCancellation);
NFS_DIAGNOSTIC_CODE(0x0078b6e0, nfs::net::LobbyCore::SetLoginCancellation);
