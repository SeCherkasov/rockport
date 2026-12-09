#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/vehicle/road_noise_sound.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
RoadNoiseSound* RoadNoiseSound::Initialize() {
    auto& sound = *static_cast<volatile RoadNoiseSound*>(this);
    sound.base.unk_1c = 0;
    sound.base.car = nullptr;
    sound.base.owner = nullptr;
    sound.base.output = nullptr;
    sound.base.unk_10 = 0;
    sound.base.unk_04 = 0;
    *reinterpret_cast<volatile unsigned char*>(&sound.base.unk_08) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    sound.unk_24 = 0;
    sound.base.vtable = static_cast<int>(::nfs::audio::kRoadNoiseDispatch.Address());
    sound.textureVoices[0] = nullptr;
    sound.surfaceVoices[0] = nullptr;
    sound.surfaceLoops[0] = nullptr;
    sound.transitionVoices[0] = nullptr;
    sound.transitionStitches[0] = nullptr;
    sound.surfaceKinds[0] = ~0u;
    sound.textureVoices[1] = nullptr;
    sound.surfaceVoices[1] = nullptr;
    sound.surfaceLoops[1] = nullptr;
    sound.transitionVoices[1] = nullptr;
    sound.transitionStitches[1] = nullptr;
    sound.surfaceKinds[1] = ~0u;
    sound.wheels = nullptr;
    return this;
}

void RoadNoiseSound::AttachController(void* controller) {
    using KindFn = void* NFS_THISCALL(void*);
    auto* const table = *static_cast<KindFn***>(controller);
    void* const record = table[1](controller);
    const int kind = (*static_cast<int*>(record) >> 4) & 0xfff;
    if (kind == 1) {
        wheels = static_cast<WheelSoundController*>(controller);
    } else if (kind == 11) {
        secondEmitter = controller;
    } else if (kind == 12) {
        firstEmitter = controller;
    }
}

int RoadNoiseSound::LevelIndex(unsigned mode) {
    switch (mode) {
        case 0: return 5;
        case 1: return 6;
        case 2: return 7;
        case 3: return 8;
        case 4: return 9;
        case 7: return 11;
        case 8: return 12;
        default: return 10;
    }
}
}  // namespace nfs::audio
