#include "game/audio/controllers/pathfinder_sound_detail.h"
#include "game/audio/state/audio_feature_gates.h"

namespace nfs::audio {
namespace pathfinder_voices {
alignas(16) constinit VoiceTable voiceTable{};
}
using namespace pathfinderdetail;
void PathfinderSoundController::Update() {
    for (unsigned i = 0; i != pathfinder_voices::kVoiceCount; ++i) {
        PathfinderVoice* voice = VoiceSlot(i);
        if (voice == nullptr) continue;
        if ((static_cast<unsigned char>(voice->flags) & 1u) != 0) {
            AudioGroupRegistry::SendCommand(voice->trackKey, reinterpret_cast<int>(&voice->clock));
        }
        voice = VoiceSlot(i);
        if ((static_cast<unsigned char>(voice->flags) & 2u) == 0) continue;
        const int position = Classify_829210(voice->trackKey);
        VoiceSlot(i)->position = static_cast<unsigned>(position);
    }
}
int PathfinderSoundController::GetHandle(unsigned index) {
    void* const stream = *reinterpret_cast<void* volatile*>(
        reinterpret_cast<unsigned>(this) + 0x28u + index * 4u);
    if (stream == nullptr) return -1;
    using HandleFn = int NFS_THISCALL(void*);
    return Slot<HandleFn>(stream, 0x54)(stream);
}
int PathfinderSoundController::InitializeIncoming(volatile PathfinderVoiceArguments& arguments) {
    auto* self = this;
    Hold(self);
    if (Global<volatile unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0u) return 0;
    unsigned index = self->voiceCount;
    PathfinderVoice* voice = arguments.voice;
    VoiceSlot(index) = voice;
    index = self->voiceCount;
    voice = VoiceSlot(index);
    const unsigned channel = arguments.channel;
    voice->index = index;
    unsigned mask = 0x01000000u << (channel & 31u);
    VoiceSlot(self->voiceCount)->channelMask = mask;
    voice = VoiceSlot(self->voiceCount);
    const unsigned group = arguments.group;
    mask |= 0x10000000u;
    voice->taggedChannel = mask;
    const unsigned tagged = (1u << (group & 31u)) | mask;
    VoiceSlot(self->voiceCount)->trackKey = tagged;
    const int result = AudioGroupRegistry::InstallBank(VoiceSlot(self->voiceCount)->bank);
    if (result >= 0) {
        VoiceSlot(self->voiceCount)->trackReady = 1;
        index = self->voiceCount;
        Hold(index);
        Controller()->CreateTrack(index);
    }
    const unsigned next = self->voiceCount + 1u;
    self->voiceCount = next;
    return __builtin_bit_cast(int, next - 1u);
}
void PathfinderSoundController::CreateTrack(unsigned index) {
    auto* self = this;
    Hold(self);
    Hold(index);
    if (VoiceSlot(index)->trackReady == 0) return;
    char name[0x40];
    if (BuildTrack(index, name) < 0) return;
    const unsigned key = VoiceSlot(index)->trackKey;
    Field<void*>(self, 0x28u + index * 4u) = PATH_createstreamimp(key, 3, 0);
    if (index == 0) AttachStream(VoiceSlot(0));
}
void PathfinderSoundController::AttachStream(PathfinderVoice* voice) {
    Hold(voice);
    void* const track = reinterpret_cast<void*>(PATH_gettrackimp(VoiceSlot(voice->index)->trackKey));
    if (track != nullptr) {
        void* const context = Field<void*>(Global<void* volatile>(NFS_AT(bss_009120E4)), 0x18);
        using AttachFn = void NFS_THISCALL(void*, unsigned, unsigned);
        AttachFn* const attach = Slot<AttachFn>(track, 0x8c);
        const unsigned clock = Field<unsigned>(context, 0x10);
        const unsigned state = Field<unsigned>(context, 0x18);
        attach(track, state, clock);
    }
    ClearEventsAfterActive(voice);
}
}  // namespace nfs::audio
