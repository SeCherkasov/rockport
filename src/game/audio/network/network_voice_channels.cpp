#include "game/audio/network/network_voice_engine.h"
#include <bit>

namespace nfs::audio {
namespace {
using VoiceNotification = void(NetworkVoiceName* name, void* context, int on);
struct __attribute__((may_alias)) ChannelControl {
    unsigned char unk00[8];
    VoiceNotification* volatile notify;
    void* volatile context;
    unsigned char unk10[0x0c];
    volatile unsigned enabledMask;
};
static_assert(offsetof(ChannelControl, notify) == 8);
static_assert(offsetof(ChannelControl, context) == 0x0c);
static_assert(offsetof(ChannelControl, enabledMask) == 0x1c);
static_assert(sizeof(ChannelControl) == 0x20);
NetworkVoiceSlot* SlotAt(NetworkVoiceSlot* base, unsigned offset) {
    return reinterpret_cast<NetworkVoiceSlot*>(reinterpret_cast<unsigned>(base) + offset);
}
unsigned AggregateState(NetworkVoiceSlot* voices, int count) {
    unsigned state = 0;
    if (count <= 0) return state;
    auto* voice = voices;
    do {
        state |= voice->unk24;
        voice = SlotAt(voice, 0x45cu);
    } while (--count != 0);
    return state;
}
}

int NetworkVoiceEngine::ApplyVoiceMaskIncoming(const volatile ControlWord* input) {
    auto* const engine = reinterpret_cast<NetworkVoiceEngineState*>(input[0]);
    auto* const control = reinterpret_cast<ChannelControl*>(engine);
    const unsigned current = control->enabledMask;
    unsigned wanted = input[1];
    if (current == wanted) return std::bit_cast<int>(current);
    int count = engine->voiceCount;
    if (count > 0) {
        unsigned index = 0;
        unsigned offset = 0;
        do {
            const unsigned freshMask = control->enabledMask;
            const unsigned bit = 1u << (index & 31u);
            if (((freshMask ^ wanted) & bit) != 0) {
                auto* const voice = SlotAt(engine->voices, offset);
                const bool on = (wanted & bit) != 0;
                if (voice->active == 0 && on) {
                    wanted &= ~bit;
                } else {
                    void* const context = control->context;
                    VoiceNotification* const notify = control->notify;
                    notify(&voice->name, context, on ? 1 : 0);
                }
            }
            count = engine->voiceCount;
            ++index;
            offset += 0x45cu;
            if (std::bit_cast<int>(index) >= count) break;
        } while (true);
    }
    control->enabledMask = wanted;
    return count;
}

unsigned NetworkVoiceEngine::ReadVoiceStateIncoming(const volatile ControlWord* input) {
    auto* const engine = reinterpret_cast<NetworkVoiceEngineState*>(input[0]);
    auto* const voices = engine->voices;
    if (!voices) return 0x80000000u;
    const int index = std::bit_cast<int>(static_cast<unsigned>(input[1]));
    if (index == -2) return AggregateState(voices, engine->voiceCount);
    if (index < 0 || index >= engine->voiceCount) return 0x80000000u;
    return SlotAt(voices, static_cast<unsigned>(index) * 0x45cu)->unk24;
}
} // namespace nfs::audio
