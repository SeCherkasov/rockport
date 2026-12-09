#include "game/audio/network/network_voice_engine.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "platform/threads.h"
#include "core/original.h"
#include "game/net/voice/voice_packet_tags.h"

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) VoiceMasks {
    unsigned char unk00[0x18];
    volatile unsigned open;
    volatile unsigned requested;
    unsigned unk20;
    volatile unsigned processing;
};
static_assert(offsetof(VoiceMasks, open) == offsetof(NetworkVoiceEngineState, unk18));
static_assert(offsetof(VoiceMasks, requested) == 0x1c);
static_assert(offsetof(VoiceMasks, processing) == offsetof(NetworkVoiceEngineState, frameSamples));
static_assert(sizeof(VoiceMasks) == 0x28);
typedef unsigned AliasWord __attribute__((may_alias));
void ResetVoice(NetworkVoiceSlot* voice) {
    auto* const words = reinterpret_cast<volatile AliasWord*>(voice);
    for (unsigned i = 0; i < sizeof(NetworkVoiceSlot) / sizeof(unsigned); ++i) words[i] = 0;
    voice->active = 0;
    voice->unk24 = 0x80;
}
}

void NetworkVoiceEngine::ReleaseVoiceIncoming(NetworkVoiceEngineState* engine,
                                             NetworkVoiceSlot* voice,
                                             const volatile ControlWord* index) {
    if (voice->active == 0) return;
    auto* const endpoint = static_cast<net::VoiceEndpointState*>(engine->endpoint);
    net::VoiceDatagramEndpoint::Send(endpoint,
        reinterpret_cast<const net::VoicePacketPeer*>(voice),
        &net::PacketTags().disconnect, sizeof(net::PacketTags().disconnect));
    const unsigned slot = *index;
    auto* const masks = reinterpret_cast<VoiceMasks*>(engine);
    const unsigned open = masks->open;
    const unsigned keep = ~(1u << (slot & 31u));
    if (open != (open & keep)) masks->open = open & keep;
    const unsigned requested = masks->requested;
    ApplyVoiceMask(engine, requested & keep);
    ResetVoice(voice);
    const unsigned freshFlags = masks->processing;
    masks->processing = freshFlags & 0xfffffeffu;
}

void NetworkVoiceEngine::ReleaseLockedIncoming(const volatile ControlWord* input) {
    auto* const engine = reinterpret_cast<NetworkVoiceEngineState*>(input[0]);
    void* const section = engine->section;
    platform::EnterCriticalSection(section);
    const int index = static_cast<int>(input[1]);
    ReleaseVoices(engine, index);
    platform::LeaveCriticalSection(section);
}
} // namespace nfs::audio
