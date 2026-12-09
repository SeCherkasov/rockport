#include "game/net/rooms/lobbycore.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// A cancel front on the network singleton, next to net/queuemessage.cpp.

namespace nfs::net {

// 0x00796E40, 20 bytes. The id is pushed once and serves the second call:
// 0x00794F80 (net/getsingleton.cpp, cdecl, no arguments, plain `ret`)
// leaves it on the stack, and 0x007930F0 (net/queuemessage.cpp, thiscall,
// one stack word, `ret 4`) takes it with the singleton in ecx. stdcall,
// one word, `ret 4`.

void NFS_STDCALL Cancel_796e40(int id) {
    void* const singleton =
        ::nfs::net::LobbyCore::Global();
    LobbyCore::CancelRequest(static_cast<LobbyCore*>(singleton), id);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00796e40, nfs::net::Cancel_796e40);
NFS_DIAGNOSTIC_CODE(0x00796e40, nfs::net::Cancel_796e40);
