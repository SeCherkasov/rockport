#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/vehicle/road_noise_voice.h"
#include "game/audio/vehicle/road_noise_construction.h"
#include "game/audio/vehicle/wheel_sound_controller.h"
#include "core/field.h"
#include "core/original.h"
#include "game/audio/vehicle/road_noise_sound.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void NFS_THISCALL SetCsisName_4b8db0(void*, void*);
int NFS_THISCALL Guarded_83198b(void*, void*);
}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

using Road4dab10SetFn = void NFS_THISCALL(void* sound, unsigned value);

using Road4dab10CreateFn = int(void* type, void* parameters, void* block);

static void ConfigureEmitter(RoadNoiseSound* soundOwner, void* volatile& slot, int wheel) {
    void* const sound = slot;
    if (sound == nullptr) {
        return;
    }
    void* const table = *static_cast<void**>(sound);
    const unsigned position = reinterpret_cast<unsigned>(
        soundOwner->wheels->GetWheelPosition(wheel, 2));
    void* const first = slot;
    At<Road4dab10SetFn*>(table, 0x38)(first, position);
    void* const second = slot;
    Slot<Road4dab10SetFn>(second, 0x40)(second, 0u);
}

void RoadNoiseSound::InitializeEffects() {
    void* const self = this;
    auto* const roadnoise = this;
    void* const state = reinterpret_cast<void*>(roadnoise->base.unk_10);
    if (state != nullptr) {
        At<int>(state, 0x3c) = 1;
    }
    if (roadnoise->wheels == nullptr) {
        roadnoise->base.unk_08 = 0;
        return;
    }
    auto& sound = *static_cast<volatile RoadNoiseSound*>(this);
    ConfigureEmitter(this, sound.firstEmitter, 0);
    ConfigureEmitter(this, sound.secondEmitter, 1);
    void* const type = reinterpret_cast<void*>(NFS_AT(bss_00914A4C));
    void* volatile* slot = &sound.textureVoices[0];
    int left = 2;
    do {
        SetCsisName_4b8db0(
            NFS_OBJ(bss_00911FA8, .field_00), self);
        unsigned char* const block = static_cast<unsigned char*>(
            ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x30u));
        road_noise_detail::Construct(block, [&] {
            if (block != nullptr) {
                unsigned char* const parameters = block + 4;
                road_noise_detail::VoiceAt(block).mode = 4;
                road_noise_detail::VoiceAt(block).level = 0;
                road_noise_detail::VoiceAt(block).pitch = 0;
                road_noise_detail::VoiceAt(block).pan = 0;
                road_noise_detail::VoiceAt(block).unk_14 = 0;
                road_noise_detail::VoiceAt(block).unk_18 = 0;
                road_noise_detail::VoiceAt(block).unk_1c = 0;
                road_noise_detail::VoiceAt(block).unk_20 = 0x61a8;
                road_noise_detail::VoiceAt(block).unk_24 = 0;
                road_noise_detail::VoiceAt(block).unk_28 = 0x7fff;
                road_noise_detail::VoiceAt(block).trailing = 0;
                if (::nfs::CodeAt<Road4dab10CreateFn>(0x00831a8au)(
                        type, parameters, block) < 0) {
                    Guarded_83198b(
                        type, reinterpret_cast<void*>(NFS_AT(data_008F0278)));
                    ::nfs::CodeAt<Road4dab10CreateFn>(0x00831a8au)(
                        type, parameters, block);
                }
            }
            *slot = block;
        }, road_noise_detail::FreeLibraryNode);
        ++slot;
    } while (--left != 0);
}

}  // namespace nfs::audio
