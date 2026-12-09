#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_session_state.h"
#include "game/net/sessions/reporting_peer_lifetime.h"
#include "game/net/sessions/reporting_peer_completion.h"
#include "game/audio/network/network_voice_engine.h"
#include "core/hook.h"
#include <bit>

namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
volatile Word& PeerWord(ReportingPeerLink* peer, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(peer) + offset);
}
volatile Half& PeerHalf(ReportingPeerLink* peer, unsigned offset) {
    return *reinterpret_cast<volatile Half*>(reinterpret_cast<unsigned>(peer) + offset);
}
unsigned FirstAddress(const ReportingSessionState* session, unsigned index) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(session) +
        0x198u + index * 0xb0u);
}
unsigned SelectPeerAddress(const ReportingSessionState* session,
                           const ReportingPeerLink* peer, unsigned first,
                           unsigned ownIndex) {
    return FirstAddress(session, ownIndex) == first
        ? static_cast<unsigned>(peer->repeatedResult) : first;
}
audio::NetworkVoiceEngineState* Voice(ReportingSessionState* session) {
    return static_cast<audio::NetworkVoiceEngineState*>(session->voice);
}
} // namespace

unsigned NFS_FASTCALL ReportingSessions::SelectPeerAddressEntry(
        const ReportingSessionState* session, const ReportingPeerLink* peer) {
    const unsigned first = static_cast<unsigned>(peer->result);
    const unsigned ownIndex = static_cast<unsigned>(session->selfIndex);
    return SelectPeerAddress(session, peer, first, ownIndex);
}

int ReportingSessions::AdvanceVoiceIncoming(ReportingSessionState* session,
                                           ReportingPeerLink* peer,
                                           const volatile unsigned* carried) {
    auto& status = peer->voice;
    const unsigned char enabled = *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(session) + 0x2cu);
    const int opening = status.state;
    if ((enabled & 2u) == 0u) {
        if (opening == 0 || opening == 5) return 0;
        ReportingPeerLifetime::CloseVoice(session, peer);
    }
    if (status.state == 0) {
        const unsigned ownIndex = static_cast<unsigned>(session->selfIndex);
        const unsigned first = static_cast<unsigned>(peer->result);
        const unsigned address = SelectPeerAddress(session, peer, first, ownIndex);
        const unsigned short port = PeerHalf(peer, 0x94);
        auto* const voice = Voice(session);
        const int slot = audio::NetworkVoiceEngine::StartLocked(voice, -1,
            reinterpret_cast<const void*>(reinterpret_cast<unsigned>(peer) + 0x68u),
            address, port, 0x1770);
        if (slot < 0) status.state = 5;
        else {
            PeerWord(peer, 0xa8) = static_cast<unsigned>(slot);
            status.state = 1;
        }
    }
    unsigned events = 0u;
    const int pollState = status.state;
    if (pollState == 1 || pollState == 3) {
        const int slot = std::bit_cast<int>(static_cast<unsigned>(PeerWord(peer, 0xa8)));
        auto* const voice = Voice(session);
        events = audio::NetworkVoiceEngine::ReadVoiceState(voice, slot);
    }
    if (status.state == 1) {
        if ((events & 1u) != 0u) {
            ReportingPeerCompletion::ReportResult(0, &status, session);
            auto* const voice = Voice(session);
            const int socket = audio::NetworkVoiceEngine::GetProperty(voice, 0x736f636bu, 0);
            session->voiceSocket = socket;
            status.state = 3;
        } else if ((events & 0x80u) != 0u) {
            if (status.requested == 1u) {
                ReportingPeerCompletion::ReportResult(1, &status, session);
                status.state = 5;
                PeerWord(peer, 0xa8) = 0xffffffffu;
            } else status.state = session->wantsPeer != 0u ? 2 : 5;
        }
    }
    if (status.state == 3 && (events & 0x80u) != 0u) {
        status.state = 5;
        PeerWord(peer, 0xa8) = 0xffffffffu;
    }
    const int settled = status.state;
    if (opening != settled) {
        const int value = std::bit_cast<int>(static_cast<unsigned>(*carried));
        void* const context = session->context;
        int notice[4] = {value, 1, opening, settled};
        session->DispatchNotice(notice, context);
    }
    return status.state != 5 ? 1 : 0;
}

int ReportingSessions::AdvanceVoice(ReportingSessionState*, ReportingPeerLink*, int) {
    __asm__ volatile(
        "lea 12(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&ReportingSessions::AdvanceVoiceIncoming) : "memory");
}
int ReportingSessions::AdvanceVoiceEntry(int) {
    __asm__ volatile(
        "lea 4(%%esp),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&ReportingSessions::AdvanceVoiceIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x0085c510, nfs::net::ReportingSessions::AdvanceVoiceEntry);
NFS_DIAGNOSTIC_CODE(0x0085c510, nfs::net::ReportingSessions::AdvanceVoiceEntry);
NFS_BIND_CODE(0x0085bf80, nfs::net::ReportingSessions::SelectPeerAddressEntry);
NFS_DIAGNOSTIC_CODE(0x0085bf80, nfs::net::ReportingSessions::SelectPeerAddressEntry);
