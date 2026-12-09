#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// Belongs next to net/bindaddress.cpp: binding a fresh socket to a session,
// or sharing the socket of another session already bound to the same
// address.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0084FCC0 -- reset the session's counters: the session in esi, nothing
// on the stack, bare `ret`, nothing read back.
NFS_PASS_ESI_CDECL_R(0, void, Reset_850ec0, (void* /*session*/),
                     0x0084fcc0u)

// 0x0084AF40, cdecl, one word: drop a socket.
// 0x0084B350, cdecl, four words: ask a socket a four-letter question.
// IPv4SocketAddress::Compare owns native 83F840, cdecl with two words.
using Compare850ec0Fn = int(const void* first, const void* second);
// 0x0084B560, cdecl, five words: arm the socket with a callback.
// 0x007D6CB0, the frame cookie check, the cookie in ecx.

// 0x00850EC0, 349 bytes. The session arrives in ecx (`mov esi,ecx`), the
// new socket in ebx (pushed at 0x00850ED8, never written) and the address
// as the one stack word. cdecl, bare `ret`: its caller 0x00851410 clears the
// word. Every exit runs the frame cookie check.
//
// 0x00850ECF..0x00850EF3: a session not in state 1 drops the socket and
//   answers -2.
// 0x00850EF4..0x00850F34: the socket fields at +0x80/+0x48 cleared, the
//   counters reset (0x0084FCC0), the four words at +0x84 and a 16-byte
//   local address zeroed.
// 0x00850F38..0x00850F82: walk the session list at 0x009C3CFC through +0x7C;
//   another session whose socket answers `bind` with this very address
//   lends that socket (0x00850FCB: stored twice, the new one dropped).
// 0x00850F84..0x00850FCA: otherwise bind; failure drops the socket, puts
//   the session to state 0 and answers -9 for -11 and -5 for the rest.
// 0x00850FE5..0x0085101C: success keeps the socket, arms it with the
//   callback 0x00850CE0, and the session goes to state 3 with answer 0.
int Bind_850ec0Body(void* session, void* socket, const void* address) {
    const unsigned cookie = runtime::StackCookie::Capture();
    if (At<int>(session, 0x94u) != 1) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(socket));
        runtime::StackCookie::Check(cookie);
        return -2;
    }

    ::nfs::StoreWord(session, 0x80u, 0);
    ::nfs::StoreWord(session, 0x48u, 0);
    Reset_850ec0(session);
    At<int>(session, 0x84u) = 0;
    At<int>(session, 0x88u) = 0;
    At<int>(session, 0x8cu) = 0;
    At<int>(session, 0x90u) = 0;
    unsigned bound[4] = {0u, 0u, 0u, 0u};

    for (void* other = NFS_OBJ(bss_009C3CFC); other != nullptr;
         other = At<void*>(other, 0x7cu)) {
        if (other == session) {
            continue;
        }
        void* const shared = At<void*>(other, 0x80u);
        if (shared == nullptr) {
            continue;
        }
        if (SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(shared), 0x62696e64u,
                                                    bound, 0x10) < 0) {
            continue;
        }
        if (::nfs::net::IPv4SocketAddress::Compare(address, bound) ==
            0) {
            void* const lent = At<void*>(other, 0x80u);
            At<void*>(session, 0x80u) = lent;
            At<void*>(session, 0x48u) = lent;
            SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(socket));
            At<int>(session, 0x94u) = 3;
            runtime::StackCookie::Check(cookie);
            return 0;
        }
    }

    const int result =
        SocketRecordPrefix::BindLocal(static_cast<SocketRecordPrefix*>(socket), address, 0x10);
    if (result < 0) {
        At<int>(session, 0x94u) = 0;
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(socket));
        runtime::StackCookie::Check(cookie);
        return result != -11 ? -5 : -9;
    }
    At<void*>(session, 0x80u) = socket;
    At<void*>(session, 0x48u) = socket;
    SocketRecordPrefix::ConfigureNotifications(
        static_cast<SocketRecordPrefix*>(socket), 2u, 0x64u, nullptr,
        CodeAddress<NfsCodePtr>(0x00850ce0u));
    At<int>(session, 0x94u) = 3;
    runtime::StackCookie::Check(cookie);
    return 0;
}

}  // namespace

NFS_TAKE_ECX_EBX_CDECL_R(1, int, Bind_850ec0,
                         ([[maybe_unused]] const void* address),
                         Bind_850ec0Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x00850ec0, nfs::net::Bind_850ec0);
NFS_DIAGNOSTIC_CODE(0x00850ec0, nfs::net::Bind_850ec0);
