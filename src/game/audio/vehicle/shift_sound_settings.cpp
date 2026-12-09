#if defined(__i386__)
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/shift_sound_fields.h"
#include "core/original.h"

namespace nfs::audio {
using namespace shift;

// 0x004b3470
int ShiftSoundController::IsActive() const {
    const int state = this->state;
    if (state == 3) {
        return 1;
    }
    if (state != 0) {
        return 1;
    }
    return 0;
}

// 0x004b36d0
void ShiftSoundController::PublishRanges() {
    base.output[0] = (this->state == 1) ? 0x7fff : 0;
    base.output[1] = (enteredState == 2) ? 0x7fff : 0;
    const int state = this->state;
    const bool wide = state == 4 || state == 5 || state == 6 || state == 7;
    base.output[2] = wide ? 0x7fff : 0;
}

// 0x004b3790
void ShiftSoundController::AttachSource(unsigned* source) {
    base.AttachSource(source);
    void* const block = base.car;
    const int value = At<int>(block, 0xc0);
    channel = value;
    pattern = static_cast<unsigned char*>(block) + 0xe4;
    channelParity = value % 2;
}

// 0x004b37d0
void ShiftSoundController::Reset() {
    postPitch = 0;
    postPitchTarget = 0;
    unk_48 = 0;
    unk_4c = 0;
    postLevel = 0;
    postLevelTarget = 0;
    this->state = 0;
    enteredState = 0;
    postActive = 0;
    timeoutActive = 0;
    neutral = 0;
    throttleRaised = 0;
    unk_5c = 1;
    Word(deadline) = 0;
    stamp = 0;
    channelParity = 0;
    unk_30 = 0;
    unk_2f = 0;
    lastThrottleTick = 0;
}

// 0x004b38e0
void ShiftSoundController::ClearPostEffects() {
    postActive = 0;
    postPitch = 0;
    postPitchTarget = 0;
    unk_48 = 0;
    unk_4c = 0;
    postLevel = 0;
    postLevelTarget = 0;
}

// 0x004b3900
void ShiftSoundController::FinishShift() {
    postActive = 0;
    postPitch = 0;
    postPitchTarget = 0;
    unk_48 = 0;
    unk_4c = 0;
    postLevel = 0;
    postLevelTarget = 0;
    this->state = 0;
    enteredState = 0;
}

// 0x004b3860
void ShiftSoundController::FillGraph(void* source, float* out, int count, float scaleFirst,
                                     float scaleSecond) {
    if (count <= 0) {
        return;
    }
    const float span = static_cast<float>(count - 1);
    float sample[4];
    for (int index = 0; index < count; ++index) {
        const float position = static_cast<float>(index) / span;
        ::nfs::CodeAt<void(void*, float, void*)>(0x005ce2b0u)(source, position,
                                                           sample);
        out[index * 2 + 0] = sample[0] * scaleFirst;
        out[index * 2 + 1] = sample[1] * scaleSecond;
    }
}
}  // namespace nfs::audio

#endif
