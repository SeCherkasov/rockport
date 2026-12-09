#include "game/net/rooms/lobby_session.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// The connection state of the messaging link, and the 'conn' notice its
// owner's callback gets on a change. The one caller is 0x008495F0.

namespace nfs::net {
namespace {


// The owner's callback at +0x8E8: cdecl, three words (the link, the
// notice and the owner's word at +0x8E4).
using Notify846d00Fn = LobbySession::ConnectionNotice;

constexpr unsigned kConnection846d00 = 0x636f6e6eu;  // 'conn'

// 0x00846D00, 78 bytes. Sets the connection state. The link in eax (`mov
// ecx,[eax+0x10]` first) and the state in edx (`cmp ecx,edx`), neither
// written before they are read; nothing on the stack, bare `ret`; the
// caller at 0x008496DA reads [edi+0x1A8] next and not eax.
//
// 0x00846D00..0x00846D08: the same state again does nothing.
// 0x00846D0A..0x00846D45: the state goes to +0x10; with a callback (+0x8E8)
//   and a state other than 7, a six-word notice on the stack gets 'conn',
//   the state, and zero in its third and sixth words (the fourth and fifth
//   are left as they are) and goes to the callback.
} // namespace

void LobbySession::SetConnectionState(LobbySession* link, int state) {
    if (link->connectionState == state) {
        return;
    }
    Notify846d00Fn* const notify = link->connectionNotice;
    link->connectionState = state;
    if (notify == nullptr || state == 7) {
        return;
    }
    unsigned notice[6];
    notice[1] = static_cast<unsigned>(state);
    notice[0] = kConnection846d00;
    notice[2] = 0;
    notice[5] = 0;
    notify(link, notice, link->connectionContext);
}

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
NFS_TAKE_EAX_EDX_CDECL_R(0, void, SetLobbyConnectionStateNative, (), LobbySession::SetConnectionState)

}  // namespace nfs::net

NFS_BIND_CODE(0x00846d00, nfs::net::SetLobbyConnectionStateNative);
NFS_DIAGNOSTIC_CODE(0x00846d00, nfs::net::SetLobbyConnectionStateNative);
