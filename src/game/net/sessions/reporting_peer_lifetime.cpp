#include "game/net/sessions/reporting_peer_lifetime.h"
#include "game/net/transport/session_transport.h"
#include "game/audio/network/network_voice_engine.h"
#include "core/hook.h"

namespace nfs::net {
void Destroy_83f4f0(void*);

namespace {
struct __attribute__((may_alias)) PeerResources {
    unsigned char unk_00[0x98];
    SessionTransportPrefix* volatile transport;
    void* volatile streamSession;
    unsigned char unk_a0[8];
    volatile int voiceSlot;
    unsigned char unk_ac[4];
};
static_assert(offsetof(PeerResources, transport) == 0x98);
static_assert(offsetof(PeerResources, streamSession) == 0x9c);
static_assert(offsetof(PeerResources, voiceSlot) == 0xa8);
static_assert(sizeof(PeerResources) == sizeof(ReportingPeerLink));

// The existing cdecl2 provider has no semantic return declaration. Native
// 85C177 carries its entire physical EAX through the final stores; this narrow
// tail keeps that reply without changing or casting the provider's prototype.
__attribute__((naked, noipa))
unsigned ReleaseVoiceReply(audio::NetworkVoiceEngineState*, int) {
    __asm__ volatile("jmp %c[provider]"
        : : [provider] "i"(&audio::NetworkVoiceEngine::ReleaseVoicesLocked) : "memory");
}
} // namespace

unsigned ReportingPeerLifetime::RetireIncoming(ReportingPeerLink* peer,
                                               const volatile unsigned* actual) {
    auto& resources = *reinterpret_cast<PeerResources*>(peer);
    void* const stream = resources.streamSession;
    if (stream != nullptr) {
        Destroy_83f4f0(stream);
        resources.streamSession = nullptr;
    }
    SessionTransportPrefix* const transport = resources.transport;
    if (transport != nullptr) {
        SessionTransport::Destroy(transport);
        resources.transport = nullptr;
    }
    const int index = resources.voiceSlot;
    peer->game.state = 5;
    unsigned reply = static_cast<unsigned>(index);
    if (index >= 0) {
        auto* const session = reinterpret_cast<ReportingSessionState*>(actual[0]);
        auto* const voice = static_cast<audio::NetworkVoiceEngineState*>(session->voice);
        reply = ReleaseVoiceReply(voice, index);
        resources.voiceSlot = -1;
    }
    peer->voice.state = 5;
    return reply;
}

unsigned ReportingPeerLifetime::Retire(ReportingSessionState*, ReportingPeerLink*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ReportingPeerLifetime::RetireIncoming) : "memory");
}

unsigned ReportingPeerLifetime::RetireEntry(ReportingSessionState*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ReportingPeerLifetime::RetireIncoming) : "memory");
}

unsigned ReportingPeerLifetime::CloseGame(ReportingPeerLink* peer) {
    auto& resources = *reinterpret_cast<PeerResources*>(peer);
    void* const stream = resources.streamSession;
    if (stream != nullptr) {
        Destroy_83f4f0(stream);
        resources.streamSession = nullptr;
    }
    SessionTransportPrefix* const transport = resources.transport;
    unsigned reply = 0u;
    if (transport != nullptr) {
        reply = SessionTransport::Destroy(transport);
        resources.transport = nullptr;
    }
    peer->game.state = 5;
    return reply;
}

unsigned ReportingPeerLifetime::CloseGameEntry() {
    __asm__ volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReportingPeerLifetime::CloseGame) : "memory");
}

unsigned ReportingPeerLifetime::CloseVoiceIncoming(ReportingPeerLink* peer,
                                                   const volatile unsigned* actual) {
    auto& resources = *reinterpret_cast<PeerResources*>(peer);
    const int index = resources.voiceSlot;
    unsigned reply = static_cast<unsigned>(index);
    if (index >= 0) {
        auto* const session = reinterpret_cast<ReportingSessionState*>(actual[0]);
        auto* const voice = static_cast<audio::NetworkVoiceEngineState*>(session->voice);
        reply = ReleaseVoiceReply(voice, index);
        resources.voiceSlot = -1;
    }
    peer->voice.state = 5;
    return reply;
}

unsigned ReportingPeerLifetime::CloseVoice(ReportingSessionState*, ReportingPeerLink*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ReportingPeerLifetime::CloseVoiceIncoming) : "memory");
}

unsigned ReportingPeerLifetime::CloseVoiceEntry(ReportingSessionState*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ReportingPeerLifetime::CloseVoiceIncoming) : "memory");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0085c120, nfs::net::ReportingPeerLifetime::RetireEntry);
NFS_DIAGNOSTIC_CODE(0x0085c120, nfs::net::ReportingPeerLifetime::RetireEntry);
NFS_BIND_CODE(0x0085c0a0, nfs::net::ReportingPeerLifetime::CloseGameEntry);
NFS_DIAGNOSTIC_CODE(0x0085c0a0, nfs::net::ReportingPeerLifetime::CloseGameEntry);
NFS_BIND_CODE(0x0085c0f0, nfs::net::ReportingPeerLifetime::CloseVoiceEntry);
NFS_DIAGNOSTIC_CODE(0x0085c0f0, nfs::net::ReportingPeerLifetime::CloseVoiceEntry);
