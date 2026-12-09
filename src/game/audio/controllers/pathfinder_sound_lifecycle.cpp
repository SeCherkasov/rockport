#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/controllers/pathfinder_sound_detail.h"
#include "game/memory/allocation/heap.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio {
using namespace pathfinderdetail;
namespace {
void DestroyControllerBase(void* payload) {
    auto& self = *static_cast<PathfinderSoundController*>(payload);
    // The native 86bb20 cleanup enters the accepted intermediate base 4b3310.
    self.base.vtable = NFS_AT_INT(rdata_00896AF0);
    self.base.Destroy();
}
void DestroyPathVoices(void* payload) {
    static_cast<PathfinderSoundController*>(payload)->DestroyVoices();
}
}
PathfinderSoundController* PathfinderSoundController::Construct() {
    auto* self = this;
    Hold(self);
    self->base.Initialize();
    self->unk_24 = 0;
    self->base.vtable = NFS_AT_INT(rdata_00896DFC, 0x48);
    self->voiceCount = 0;
    Global<unsigned volatile>(NFS_AT(bss_00911EBC)) = 0;
    self->ClearStreams();
    return self;
}
void PathfinderSoundController::ClearStreams() {
    for (unsigned i = 0; i != 4; ++i) {
        if (streams[i] != nullptr) streams[i] = nullptr;
    }
}
void PathfinderSoundController::DestroyVoices() {
    auto* self = this;
    Hold(self);
    for (unsigned i = 0; i != 4; ++i) {
        PathfinderVoice* voice = VoiceSlot(i);
        if (voice == nullptr) continue;
        self->StopVoice(voice);
        VoiceSlot(i) = nullptr;
        self->ClearStreams();
    }
}
void PathfinderSoundController::Destroy() {
    base.vtable = NFS_AT_INT(rdata_00896DFC, 0x48);
    platform::RunWithRuntimeCleanup(DestroyPathVoices, DestroyControllerBase, this);
}
void* PathfinderSoundController::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0 && this != nullptr) {
        memory::HeapFree(this);
    }
    return this;
}
void PathfinderSoundController::StopVoice(PathfinderVoice* voice) {
    auto* self = this;
    Hold(self);
    Hold(voice);
    const unsigned char active = voice->active;
    if (VoiceSlot(voice->index) != nullptr) {
        if (active != 0) {
            AudioGroupRegistry::StopTracks(voice->trackKey);
            SendVoice(self, voice);
        }
        AudioGroupRegistry::RemoveBanks(__builtin_bit_cast(int, voice->trackKey));
        VoiceSlot(voice->index) = nullptr;
        self->voiceCount = self->voiceCount - 1u;
    }
    bool empty = VoiceSlot(0) == nullptr;
    if (VoiceSlot(1) != nullptr) empty = false;
    if (VoiceSlot(2) != nullptr) empty = false;
    if (VoiceSlot(3) == nullptr && empty) {
        ::nfs::audio::AudioLibraryMutex::Enter();
        Shutdown_82a020();
        ::nfs::audio::AudioLibraryMutex::Leave();
        self->ClearStreams();
    }
    if (__builtin_bit_cast(int, static_cast<unsigned>(self->voiceCount)) < 0) {
        self->voiceCount = 0;
    }
}
}  // namespace nfs::audio
