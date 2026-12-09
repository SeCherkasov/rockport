#include "game/string/byte_string.h"
#include "game/memory/allocation/heap.h"
#include "game/net/transport/callback_registry.h"
#include "game/audio/network/network_voice_engine.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_session_state.h"
#include "game/net/transport/peer_lookup_sessions.h"
#include "game/net/transport/peer_lookup_controller.h"
#include "game/net/transport/session_transport.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
namespace nfs::net {
namespace {
struct __attribute__((may_alias)) StartArguments {
    void* volatile session;
    const char* volatile name;
    const void* volatile setup;
};
static_assert(sizeof(StartArguments) == 12);
void ConfigureTimers(ReportingSessionState& self) {
    void* const voice = self.voice;
    const unsigned voicePeriod = self.voicePeriod;
    if (voice != nullptr) ::nfs::audio::NetworkVoiceEngine::SetProperty(
        static_cast<::nfs::audio::NetworkVoiceEngineState*>(voice), 0x74696d65u,
        static_cast<int>(voicePeriod));
    void* const peer = self.peer;
    const unsigned multiplier = self.tickMultiplier;
    if (peer != nullptr) {
        const unsigned period = static_cast<unsigned>(self.period);
        int duration = static_cast<int>(period * multiplier);
        if (duration > 0xea60) duration = 0xea60;
        PeerLookupController::SetProperty(peer, 0x74696d65u,
            static_cast<unsigned>(duration));
    }
}
void PublishSetup(ReportingSessionState& self, const void* source) {
    const auto* words = static_cast<const volatile unsigned*>(source);
    for (unsigned i = 0; i < 16; ++i) self.setup[i] = words[i];
}
}  // namespace
int ReportingSessions::StartIncoming(const void* originalArguments) {
    const auto& arguments = *static_cast<const StartArguments*>(originalArguments);
    void* const transport = SessionTransport::Create();
    // The first incoming cell is read only after transport construction.
    void* session = arguments.session;
    asm volatile("" : "+r"(session) :: "memory");
    auto& self = *static_cast<ReportingSessionState*>(session);
    self.transport = transport;
    if (transport == nullptr) return 0;
    if (self.wantsPeer != 0) {
        void* const peer = PeerLookupSessions::Create(self.host, 0xe4a, self.title,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        self.peer = peer;
        if (peer == nullptr) self.wantsPeer = 0;
    }
    ConfigureTimers(self);
    const char* const name = arguments.name;
    ::nfs::str::bytes::CopyPaddedTerminated(self.name, name, 0x20u);
    // The copy may change the original third cell.
    const void* const setup = arguments.setup;
    PublishSetup(self, setup);
    return ::nfs::CodeAt<int(void*, void*, const char*, const char*)>(0x0083eb80u)(
        self.transport, self.title, self.name,
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
}
int ReportingSessions::Start(void* session, const char* name, const void* setup) {
    StartArguments arguments{session, name, setup};
    return StartIncoming(&arguments);
}

char* ReportingSessions::StartWithTitleIncoming(const volatile unsigned* actual) {
    const auto* const setup = reinterpret_cast<const void*>(actual[3]);
    const auto* const name = reinterpret_cast<const char*>(actual[2]);
    auto* const session = reinterpret_cast<ReportingSessionState*>(actual[0]);
    Start(session, name, setup);
    // Read the caller's title after Start; it may have run callbacks.
    const auto* const title = reinterpret_cast<const char*>(actual[1]);
    return str::bytes::CopyPaddedTerminated(session->title, title, sizeof session->title);
}

char* ReportingSessions::StartWithTitle(ReportingSessionState*, const char*,
                                       const char*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StartWithTitleIncoming) : "memory");
}

void ReportingSessions::Destroy(void* session) {
    asm volatile("" : "+r"(session) :: "memory");
    auto& self = *static_cast<ReportingSessionState*>(session);
    ReportingSessions::ClearPeers(session);
    CallbackRegistry::Remove(&ReportingSessions::TurnWhenLive, session);
    void* const voice = self.voice;
    if (voice != nullptr && self.ownsVoice == 1) audio::NetworkVoiceEngine::Stop(
        static_cast<audio::NetworkVoiceEngineState*>(voice));
    void* const transport = self.transport;
    if (transport != nullptr) SessionTransport::Destroy(static_cast<SessionTransportPrefix*>(transport));
    void* const peer = self.peer;
    if (peer != nullptr) PeerLookupSessions::Destroy(peer);
    ::nfs::memory::HeapFree(session);
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0085d2f0, nfs::net::ReportingSessions::StartWithTitle);
NFS_DIAGNOSTIC_CODE(0x0085d2f0, nfs::net::ReportingSessions::StartWithTitle);
