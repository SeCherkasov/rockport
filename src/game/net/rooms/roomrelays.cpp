#include "game/net/rooms/lobby_session.h"
#include "core/hook.h"

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00847BD0 -- LobbySession::PublishRosterAddition: session, record,
// callback, context, timeout; cdecl, five words, answers a status.

// 0x00847E10, 23 bytes. Sets bit 0x80000 of the record's flag word at
// +0xF8 and tail jumps to 0x00847BD0 with the same five words (the store
// back into the record's own slot writes the value it read). Called from
// 0x00839610. cdecl, five words, bare `ret` (the callee's).
int PublishMarked_847e10(void* session, void* record, void* callback,
                         void* context, int timeout) {
    At<unsigned>(record, 0xf8) |= 0x80000u;
    return LobbySession::PublishRosterAddition(
        LobbySession::Borrow(session), record, callback, context, timeout);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00847e10, nfs::net::PublishMarked_847e10);
NFS_DIAGNOSTIC_CODE(0x00847e10, nfs::net::PublishMarked_847e10);
