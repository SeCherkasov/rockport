#include "game/net/rooms/lobbycore.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Next to frontend/personamessages.cpp, which calls it.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00794F80 (net/getsingleton.cpp): cdecl, nothing on the stack, answers
// the singleton 0x009B57D8.

}  // namespace

// 0x00796C00, 34 bytes. Reads the id the argument points at, cancels it on
// the singleton (0x00794F80, then 0x007930F0 -- the id pushed before the
// first call is left on the stack as the second one's argument, since the
// first takes nothing), and clears the byte at +0x00. Thiscall, one word,
// `ret 0x4`.
void NFS_THISCALL Cancel_796c00(void* self, int* id) {
    const int value = *id;
    void* const registry = ::nfs::net::LobbyCore::Global();
    ::nfs::net::LobbyCore::CancelRequest(
        static_cast<::nfs::net::LobbyCore*>(registry), value);
    At<unsigned char>(self, 0x0) = 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00796c00, nfs::frontend::Cancel_796c00);
NFS_DIAGNOSTIC_CODE(0x00796c00, nfs::frontend::Cancel_796c00);
