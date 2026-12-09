#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_session_state.h"
#include "game/net/transport/peer_lookup_sessions.h"
#include "game/net/transport/peer_lookup_controller.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include <bit>

// Advance the pending close, then relay/direct traffic and game/voice opens.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void RetryPendingClose(ReportingSessionState* session) {
    if (session->pendingClose != 0) {
        PeerLookupController::Advance(session->peer);
        int first;
        int second;
        // Advance can replace the controller before the close is retried.
        if (PeerLookupSessions::Close(session->peer, &first, &second) != 0)
            session->pendingClose = 0;
    }
}

unsigned PollPendingClose(ReportingSessionState* session)
    __attribute__((noipa, force_align_arg_pointer));
unsigned PollPendingClose(ReportingSessionState* session) {
    RetryPendingClose(session);
    return session->pendingClose;
}

}  // namespace

NFS_TAKE_ESI_CDECL_R(0, unsigned, PollPendingCloseEntry, (), PollPendingClose)

// 0x0085CA00, 427 bytes. The session arrives in eax (`mov esi,eax` is the
// first touch; both callers 0x0085D0F0 and 0x0085D110 load it there), no
// stack words, bare `ret`; answers the sum of the relay and direct turns.
// The links are 0xB0 bytes apart from +0x198, +0x190 counts them, +0xD4 is
// the session's own index and is passed over.
//
// 0x0085CA08..0x0085CA38: a pending close (+0x170) is advanced and asked
//   again; once it is done +0x170 is cleared.
// 0x0085CA3E..0x0085CAA0: the relay turn of every link; unless +0x18C is 1
//   the pass stops after the first link while +0x178 is clear.
// 0x0085CAA2..0x0085CAE0: the direct turn of every link.
// 0x0085CAE2..0x0085CB4C: the first request (state at +0x88 of the link)
//   is sent when it stands at 2 and no link so far has its word at +0x8E
//   set, or +0x170 was; the same early stop as the relay pass.
// 0x0085CB4E..0x0085CB9D: the second request (state at +0x90, word at
//   +0x96), without the early stop.
int NFS_REGPARM3 ReportingSessions::AdvanceLinks(void* session) {
    auto* const state = static_cast<ReportingSessionState*>(session);
    RetryPendingClose(state);
    int relayCount = state->linkCount;
    unsigned seen = state->pendingClose;
    unsigned total = 0;
    unsigned char* const links =
        static_cast<unsigned char*>(session) + 0x198;

    for (int i = 0; i < relayCount; relayCount = state->linkCount, ++i) {
        if (i == At<int>(session, 0xd4)) {
            continue;
        }
        total += static_cast<unsigned>(ReportingSessions::AdvanceGameRelay(
            state,
            reinterpret_cast<ReportingPeerLink*>(links + i * 0xb0), i));
        if (At<int>(session, 0x18c) != 1 && At<int>(session, 0x178) == 0) {
            break;
        }
    }

    for (int i = 0; i < At<int>(session, 0x190); ++i) {
        if (i == At<int>(session, 0xd4)) {
            continue;
        }
        total += static_cast<unsigned>(ReportingSessions::AdvanceVoice(
            state,
            reinterpret_cast<ReportingPeerLink*>(links + i * 0xb0), i));
    }

    for (int i = 0; i < At<int>(session, 0x190); ++i) {
        if (i == At<int>(session, 0xd4)) {
            continue;
        }
        unsigned char* const link = links + i * 0xb0;
        if (At<int>(link, 0x88) == 2 && seen == 0) {
            ReportingSessions::OpenPeer(session, link + 0x88, link, i, 0);
        }
        seen |= At<unsigned short>(link, 0x8e);
        if (At<int>(session, 0x18c) != 1 && At<int>(session, 0x178) == 0) {
            break;
        }
    }

    for (int i = 0; i < At<int>(session, 0x190); ++i) {
        if (i == At<int>(session, 0xd4)) {
            continue;
        }
        unsigned char* const link = links + i * 0xb0;
        if (At<int>(link, 0x90) == 2 && seen == 0) {
            ReportingSessions::OpenPeer(session, link + 0x90, link, i, 1);
        }
        seen |= At<unsigned short>(link, 0x96);
    }
    return std::bit_cast<int>(total);
}


}  // namespace nfs::net

NFS_BIND_CODE(0x0085ca00, nfs::net::ReportingSessions::AdvanceLinks);
NFS_DIAGNOSTIC_CODE(0x0085ca00, nfs::net::ReportingSessions::AdvanceLinks);
NFS_BIND_CODE(0x0085c720, nfs::net::PollPendingCloseEntry);
NFS_DIAGNOSTIC_CODE(0x0085c720, nfs::net::PollPendingCloseEntry);
