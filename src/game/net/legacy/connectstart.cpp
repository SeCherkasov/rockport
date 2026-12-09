#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// The connecting twin of 0x0084E910 (net/listenstart.cpp): the peer's
// address into the session's own at +0x84, a stream socket, a connect, and
// the session moves to state 2.

namespace nfs::net {

// 0x0084E160 -- clear the session's counters: the session in esi (`mov
// [esi+0xc4],eax` at 0x0084E162, esi never written), nothing on the
// stack, bare `ret`.
NFS_PASS_ESI_CDECL_R(0, void, ResetCounters_84ea50, (void* /*session*/),
                     0x0084e160u)

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0084AE70 -- a socket record, cdecl (family, type, protocol).
// 0x0084B000 -- connect, cdecl (socket, address, length).
// 0x0084B560 -- file a callback with the socket record, cdecl, five words.

}  // namespace

// 0x0084EA50, 198 bytes. (session, address text) on the stack; cdecl, bare
// `ret`. The answer:
//   -2  the session is not in state 1 (+0x94), or already has a socket
//       at +0x80;
//   -3  0x0083FC90 does not answer exactly 3 for the text;
//   -4  no socket record (stored to +0x80 and +0x48 either way);
//    0  the connect was started (its answer is not read), 0x0084B560 filed
//       (2, 0x64, the session, 0x0084E570), and the session is in state 2.
// 0x0084EA78..0x0084EA98: the address at +0x84 is AF_INET and zero before
// the text fills it.
int StartConnecting_84ea50(unsigned char* session, const char* text) {
    if (At<int>(session, 0x94) != 1 || At<void*>(session, 0x80) != nullptr) {
        return -2;
    }
    unsigned char* const address = session + 0x84;
    At<unsigned short>(address, 0x0) = 2;
    At<unsigned short>(session, 0x86) = 0;
    At<unsigned>(session, 0x88) = 0;
    At<unsigned>(session, 0x8c) = 0;
    At<unsigned>(session, 0x90) = 0;
    if (IPv4SocketAddress::Fill(address, text) != 3) {
        return -3;
    }
    ResetCounters_84ea50(session);
    void* const socket =
        SocketRecordPrefix::Open(2, 1, 0);
    At<void*>(session, 0x80) = socket;
    At<void*>(session, 0x48) = socket;
    if (socket == nullptr) {
        return -4;
    }
    SocketRecordPrefix::Connect(reinterpret_cast<SocketRecordPrefix*>(socket), address,
                                                           0x10);
    SocketRecordPrefix::ConfigureNotifications(
        static_cast<SocketRecordPrefix*>(At<void*>(session, 0x80)), 2u, 0x64u,
        session, CodeAddress<NfsCodePtr>(0x0084e570u));
    At<int>(session, 0x94) = 2;
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084ea50, nfs::net::StartConnecting_84ea50);
NFS_DIAGNOSTIC_CODE(0x0084ea50, nfs::net::StartConnecting_84ea50);
