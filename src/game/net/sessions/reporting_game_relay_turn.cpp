#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_session_state.h"
#include "game/net/sessions/reporting_peer_completion.h"
#include "game/net/sessions/reporting_peer_lifetime.h"
#include "game/net/transport/session_transport.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/time/clock.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::net {
void SetLimit_83e5e0(void*, unsigned, int);
void* PickTransport_83e860(void*);
void* Refresh_83f560(void*);
void* MakeConnection_83f420(void*, void*, int);
int FormatBoundedText_846010(char*, unsigned, const char*, ...);
namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
volatile Word& PeerWord(ReportingPeerLink* peer, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(peer) + offset);
}
void* PeerPointer(ReportingPeerLink* peer, unsigned offset) {
    return reinterpret_cast<void*>(static_cast<unsigned>(PeerWord(peer, offset)));
}
unsigned SessionWord(ReportingSessionState* session, unsigned offset) {
    return Read(reinterpret_cast<unsigned>(session) + offset);
}
// The native local packet is opening state, four notice words, two text
// buffers, then its saved guard word. Preserve their relative aliasing.
struct RelayFrame {
    int opening;
    int notice[4];
    char detail[0x40];
    char line[0x80];
    volatile unsigned cookie;
};
static_assert(offsetof(RelayFrame, detail) == 0x14);
static_assert(offsetof(RelayFrame, line) == 0x54);
static_assert(offsetof(RelayFrame, cookie) == 0xd4);
static_assert(sizeof(RelayFrame) == 0xd8);

} // namespace

int ReportingSessions::AdvanceGameRelayIncoming(ReportingSessionState* session,
                                               ReportingPeerLink* peer,
                                               const volatile unsigned* carried) {
    RelayFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    auto& status = peer->game;
    const unsigned enabled = *reinterpret_cast<const volatile Byte*>(
        reinterpret_cast<unsigned>(session) + 0x2cu);
    frame.opening = status.state;
    if ((enabled & 1u) == 0) {
        if (frame.opening == 0 || frame.opening == 5) {
            const unsigned cookie = frame.cookie;
            return std::bit_cast<int>(runtime::StackCookie::PreserveReply(cookie, 0));
        }
        ReportingPeerLifetime::CloseGame(peer);
    }

    if (status.state == 0) {
        void* const request = SessionTransport::Create();
        PeerWord(peer, 0x98) = reinterpret_cast<unsigned>(request);
        if (request == nullptr) status.state = 5;
        else {
            const unsigned minp = SessionWord(session, 0xe4);
            if (minp != 0)
                SetLimit_83e5e0(request, 0x6d696e70u, std::bit_cast<int>(minp));
            const unsigned mout = SessionWord(session, 0xe8);
            if (mout != 0) {
                void* const current = PeerPointer(peer, 0x98);
                SetLimit_83e5e0(current, 0x6d6f7574u, std::bit_cast<int>(mout));
            }
            const unsigned mwid = SessionWord(session, 0xec);
            if (mwid != 0) {
                void* const current = PeerPointer(peer, 0x98);
                SetLimit_83e5e0(current, 0x6d776964u, std::bit_cast<int>(mwid));
            }
            const unsigned pairingCode = BuildPairChannelName(
                session, peer, frame.detail, 0x40);
            const unsigned offset = static_cast<unsigned>(session->selfIndex) * 0xb0u;
            const unsigned ownAddress = Read(reinterpret_cast<unsigned>(session) + 0x198u + offset);
            unsigned address = PeerWord(peer, 0);
            if (ownAddress == address) address = PeerWord(peer, 4);
            const unsigned port = status.port;
            const int gamePort = session->gamePort;
            const char* const host = IPv4SocketAddress::FormatHostWord(address);
            FormatBoundedText_846010(frame.line, 0x80,
                reinterpret_cast<const char*>(NFS_AT(rdata_008C7AC0)),
                host, gamePort, port, frame.detail);
            void* const current = PeerPointer(peer, 0x98);
            // The sender's second physical word is the pairing order code;
            // retain the existing provider signature without inventing a pointer.
            using Send = void(void*, const char*, const char*);
            ::nfs::CodeAt<Send>(0x0083e650u)(current,
                reinterpret_cast<const char*>(pairingCode), frame.line);
            status.state = 1;
            const unsigned now = time::TickCount();
            PeerWord(peer, 0xa4) = now;
        }
    }

    if (status.state == 1) {
        void* const answer = PickTransport_83e860(PeerPointer(peer, 0x98));
        if (answer != nullptr) {
            const int capacity = std::bit_cast<int>(SessionWord(session, 0x30));
            void* const taken = MakeConnection_83f420(answer, nullptr, capacity);
            PeerWord(peer, 0x9c) = reinterpret_cast<unsigned>(taken);
            if (taken != nullptr) {
                ReportingPeerCompletion::ReportResult(0, &status, session);
                void* const current = PeerPointer(peer, 0x98);
                using Value = int(void*, unsigned);
                const int socket = ::nfs::CodeAt<Value>(0x0083ea90u)(current, 0x736f636bu);
                session->gameSocket = socket;
                status.state = 3;
            } else status.state = 5;
        }
        const unsigned now = time::TickCount();
        const unsigned started = PeerWord(peer, 0xa4);
        if (std::bit_cast<int>(now - started) > 0x2710) {
            ReportingPeerLifetime::CloseGame(peer);
            if (status.requested == 0) status.state = session->wantsPeer != 0 ? 2 : 5;
            else {
                ReportingPeerCompletion::ReportResult(1, &status, session);
                status.state = 5;
            }
        }
    }

    if (status.state == 3) {
        void* const reader = Refresh_83f560(PeerPointer(peer, 0x9c));
        const unsigned base = reinterpret_cast<unsigned>(reader);
        const unsigned active = *reinterpret_cast<const volatile Byte*>(base + 0x55u);
        bool close = active == 0;
        if (!close) {
            const unsigned produced = Read(base);
            const unsigned consumed = Read(base + 0x20u);
            const int limit = std::bit_cast<int>(SessionWord(session, 0xdc));
            close = std::bit_cast<int>(produced - consumed) > limit;
        }
        if (close) ReportingPeerLifetime::CloseGame(peer);
    }
    const int settled = status.state;
    const int opening = frame.opening;
    if (opening != settled) {
        const int value = std::bit_cast<int>(static_cast<unsigned>(*carried));
        frame.notice[3] = settled;
        void* const context = session->context;
        frame.notice[2] = opening;
        frame.notice[0] = value;
        frame.notice[1] = 0;
        session->dispatching = 1;
        session->notice(session, frame.notice, context);
        session->dispatching = 0;
    }
    const unsigned reply = status.state != 5 ? 1u : 0u;
    const unsigned cookie = frame.cookie;
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(cookie, reply));
}

int ReportingSessions::AdvanceGameRelay(ReportingSessionState*, ReportingPeerLink*, int) {
    asm volatile("lea 12(%%esp),%%eax\n\tpush %%eax\n\t"
        "push 12(%%esp)\n\tpush 12(%%esp)\n\tcall %c[body]\n\t"
        "add $12,%%esp\n\tret"
        : : [body] "i"(&AdvanceGameRelayIncoming) : "memory");
}
int ReportingSessions::AdvanceGameRelayEntry(ReportingPeerLink*, int) {
    asm volatile("mov 4(%%esp),%%eax\n\tlea 8(%%esp),%%edx\n\t"
        "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %c[body]\n\t"
        "add $12,%%esp\n\tret"
        : : [body] "i"(&AdvanceGameRelayIncoming) : "memory");
}
} // namespace nfs::net
NFS_BIND_CODE(0x0085c260, nfs::net::ReportingSessions::AdvanceGameRelayEntry);
NFS_DIAGNOSTIC_CODE(0x0085c260, nfs::net::ReportingSessions::AdvanceGameRelayEntry);
