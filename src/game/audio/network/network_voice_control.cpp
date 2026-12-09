#include "game/audio/network/network_voice_engine.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "core/original.h"
#include <bit>

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) MicrophoneProperty {
    unsigned char unk00[0x18];
    volatile int value;
};
static_assert(offsetof(MicrophoneProperty, value) == offsetof(NetworkVoiceEngineState, unk18));
static_assert(sizeof(MicrophoneProperty) == 0x1c);
using EndpointValue = int(void* endpoint); // Accepted 866C50, cdecl one word.
NetworkVoiceSlot* SlotAt(NetworkVoiceSlot* base, unsigned offset) {
    return reinterpret_cast<NetworkVoiceSlot*>(reinterpret_cast<unsigned>(base) + offset);
}
void DropSelected(NetworkVoiceEngineState* engine, int index) {
    if (index == -2) {
        if (engine->voiceCount <= 0) return;
        unsigned each = 0;
        unsigned offset = 0;
        do {
            auto* const voice = SlotAt(engine->voices, offset);
            NetworkVoiceEngine::ReleaseVoice(engine, voice, std::bit_cast<int>(each));
            const int freshCount = engine->voiceCount;
            ++each;
            offset += 0x45cu;
            if (std::bit_cast<int>(each) >= freshCount) break;
        } while (true);
    } else if (index >= 0 && index < engine->voiceCount) {
        auto* const voices = engine->voices;
        NetworkVoiceEngine::ReleaseVoice(
            engine, SlotAt(voices, static_cast<unsigned>(index) * 0x45cu), index);
    }
}
unsigned CountActive(NetworkVoiceEngineState* engine) {
    if (engine->voiceCount <= 0) return 0;
    auto* voice = engine->voices;
    unsigned remaining = static_cast<unsigned>(engine->voiceCount);
    unsigned live = 0;
    // The native first positive-count test precedes the distinct loop-count read.
    do {
        if (voice->active != 0) ++live;
        voice = SlotAt(voice, 0x45cu);
    } while (--remaining != 0);
    return live;
}
}

unsigned long long NetworkVoiceEngine::QueryIncoming(volatile ControlWord* input) {
    const unsigned tag = input[1];
    if (tag == 0x6d696372u) {
        const auto* const engine = reinterpret_cast<const MicrophoneProperty*>(input[0]);
        return static_cast<unsigned>(engine->value);
    }
    if (tag == 0x69646576u || tag == 0x6f646576u) {
        auto* const engine = reinterpret_cast<NetworkVoiceEngineState*>(input[0]);
        input[1] = tag;
        void* const device = engine->device;
        input[0] = reinterpret_cast<unsigned>(device);
        return 1ull << 32; // Private discriminator; the entry tail preserves all three actual words.
    }
    if (tag == 0x736f636bu) {
        auto* const engine = reinterpret_cast<NetworkVoiceEngineState*>(input[0]);
        void* const endpoint = engine->endpoint;
        return static_cast<unsigned>(::nfs::CodeAt<EndpointValue>(0x00866c50u)(endpoint));
    }
    return 0xffffffffu;
}

void NetworkVoiceEngine::ReleaseIncoming(const volatile ControlWord* input) {
    const int index = std::bit_cast<int>(static_cast<unsigned>(input[1]));
    auto* const engine = reinterpret_cast<NetworkVoiceEngineState*>(input[0]);
    DropSelected(engine, index);
    if (CountActive(engine) != 0) return;
    void* const endpoint = engine->endpoint;
    if (endpoint) {
        net::VoiceDatagramEndpoint::Close(static_cast<net::VoiceEndpointState*>(endpoint));
        engine->endpoint = nullptr;
    }
}
} // namespace nfs::audio
