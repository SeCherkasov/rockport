#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// 0x0084E910 -- 314 bytes, cdecl, bare `ret`, two stack words: the session at
// [esp+0x1C] behind one push and the address text at [esp+0x24] behind two.
// One caller: 0x0084EB20.
//
// The 0x14 of frame is the sixteen bytes of one address and the /GS cookie
// behind them -- ds:0x00906980 into [esp+0x14] at 0x0084E91D and out again
// into ecx before each of the five `ret`s. The guard is the compiler's and
// is not written out here.
//
// The answer is a number, and every refusal has its own:
//
//   -2  the session is not in state 1 (+0x94), or it already has a socket
//       at +0x80.
//   -3  0x0083FC90 does not answer bit 1 for the text. The sixteen bytes it
//       fills are AF_INET and nothing else when it gets them (0x0084E949).
//   -4  no socket record. This one is a stream socket -- 0x0084AE70 with
//       (AF_INET, SOCK_STREAM, 0) -- where the broadcast service asks for a
//       datagram one. It goes to +0x80 and +0x48 whether it is null or not.
//   -5  the bind fails. The socket is closed again and both fields go back
//       to zero.
//    0  bound, listening with a backlog of five, and the session moves to
//       state 3.
//
// 0x0084E160 runs between the address and the socket; it takes the session
// in esi, having written nothing there first, and clears the six counters
// and the deadline the session keeps above +0x9C.
//
// 0x0084B560 files (2, 0x64, the session, 0x0084E570) with the socket
// record, the same shape the broadcast service files 0x0084C630 with.

namespace nfs::net {
namespace {

// 0x0084E160 -- the session in esi, nothing on the stack. Still the game's.
NFS_PASS_ESI_CDECL_R(0, void, ResetCounters_84e160, (void*), 0x0084e160u)

// 0x0084AE70 -- cdecl, three stack words. Ours:
// SocketRecordPrefix::Open.
// 0x0084AF40 -- cdecl, one stack word. Ours: nfs::net::CloseSocket_84af40.
// 0x0084B560 -- cdecl, five stack words. Ours: SocketRecordPrefix::ConfigureNotifications.

// The accept callback 0x0084B560 files with the socket record.
constexpr unsigned kAcceptor = 0x0084e570u;

struct Address {
    unsigned short family;
    unsigned short port;
    unsigned host;
    unsigned tail[2];
};

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

int StartListening_84e910(void* session, const char* text) {
    if (At<int>(session, 0x94) != 1) {
        return -2;
    }
    if (At<void*>(session, 0x80) != nullptr) {
        return -2;
    }

    Address local;
    local.family = 2;
    local.port = 0;
    local.host = 0;
    local.tail[0] = 0;
    local.tail[1] = 0;

    const int filled = IPv4SocketAddress::Fill(&local, text);
    if ((filled & 2) == 0) {
        return -3;
    }

    ResetCounters_84e160(session);

    void* const socket = SocketRecordPrefix::Open(2, 1, 0);
    At<void*>(session, 0x80) = socket;
    At<void*>(session, 0x48) = socket;
    if (socket == nullptr) {
        return -4;
    }

    if (SocketRecordPrefix::BindLocal(static_cast<SocketRecordPrefix*>(socket), &local, 0x10) < 0) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(At<void*>(session, 0x80)));
        At<void*>(session, 0x80) = nullptr;
        At<void*>(session, 0x48) = nullptr;
        return -5;
    }

    SocketRecordPrefix::Listen(static_cast<SocketRecordPrefix*>(At<void*>(session, 0x80)), 5);
    SocketRecordPrefix::ConfigureNotifications(
        static_cast<SocketRecordPrefix*>(At<void*>(session, 0x80)), 2u, 0x64u,
        session, CodeAddress<NfsCodePtr>(kAcceptor));

    At<int>(session, 0x94) = 3;
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084e910, nfs::net::StartListening_84e910);
NFS_DIAGNOSTIC_CODE(0x0084e910, nfs::net::StartListening_84e910);
