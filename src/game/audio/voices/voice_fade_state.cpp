#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/state/audio_clock_state.h"
#include "game/audio/voices/voice_fade_state.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
} // namespace

// Cross-stage state is only an action and an integer. Each full FP chain stays
// inside its compute operation, with the original volatile float roundpoints.
struct VoiceFadeState::Update {
    enum Action { Skip, Complete, SetValue } action = Skip;
    int value = 0;
};

// Native4 cdecl1/RET0 boundaries call ordinary compiler-aligned stages.
__attribute__((force_align_arg_pointer))
void VoiceFadeState::StepVolume(VoiceFadeState* record) {
    Update update;
    record->ComputeVolumeStep(update);
    if (update.action == Update::Complete) {
        record->FinishVolume();
    } else if (update.action == Update::SetValue) {
        record->SetVolume(update.value);
    }
}

__attribute__((force_align_arg_pointer))
void VoiceFadeState::StepChannel(VoiceFadeState* record) {
    Update update;
    record->ComputeChannelStep(update);
    if (update.action == Update::Complete) {
        record->FinishChannel(update.value);
    } else if (update.action == Update::SetValue) {
        record->SetChannel(update.value);
    }
}

// 82D820: wide completion comparison precedes rounded progress shaping.
void VoiceFadeState::ComputeVolumeStep(Update& update) {
    const short target = volumeFade.target;
    const short start = volumeFade.start;
    const float targetLevel = static_cast<int>(target);
    const float startLevel = static_cast<int>(start);

    unsigned packed = (volumeFade.durationWord << 16) |
                      (static_cast<unsigned>(static_cast<int>(start)) & 0xff80u);
    packed &= 0xffffff80u;
    packed |= volumeFade.curveBytes[0] & 0x7fu;
    long double spread = static_cast<long double>(targetLevel) - startLevel;
    const unsigned rising = spread < NFS_OBJ(sharedFloatZero) ? 0u : 1u;
    packed ^= ((rising << 7) ^ packed) & 0x80u;

    const unsigned elapsed =
        ::nfs::audio::AudioGroupTimestamp() - volumeFade.startedAt;
    long double since = static_cast<int>(elapsed);
    if (static_cast<int>(elapsed) < 0) {
        since += NFS_OBJ(sharedUnsigned32WrapFloat);
    }
    const long double duration = static_cast<int>(packed >> 16);
    const long double progress = since / duration;
    volatile float progressSlot = progress;

    if (progress >= NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
        update.action = Update::Complete;
        update.value = target;
        return;
    }

    float t = progressSlot;
    if ((packed & 0x80u) != 0u) {
        volatile float turned = NFS_OBJ(sharedUnitAndBaseInterface, .unity) - t;
        t = turned;
    }
    long double gain;
    switch (packed & 0x7fu) {
        case 1u:
            gain = static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - t;
            break;
        case 2u:
            gain = static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) -
                   static_cast<long double>(t) * t;
            break;
        case 3u:
            gain = static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / t *
                   NFS_OBJ(rdata_008C613C, .field_00);
            break;
        default:
            gain = NFS_OBJ(earlySharedFloatNegativeOne);
            break;
    }
    const long double base = target < start ? targetLevel : startLevel;
    if (spread < NFS_OBJ(sharedFloatZero)) {
        spread = -spread;
    }
    if (!(gain >= NFS_OBJ(sharedFloatZero))) {
        return;
    }
    if (!(gain <= NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        return;
    }
    const long double volume = static_cast<int>(volumePercent);
    update.value = ::nfs::math::IntegerConversion::ToInt32((gain * spread + base) * volume *
                                        NFS_OBJ(earlySharedFloat0p01));
    update.action = Update::SetValue;
}

// 82D9F0: same original numeric chain over the second track, unscaled.
void VoiceFadeState::ComputeChannelStep(Update& update) {
    const short target = channelFade.target;
    const short start = channelFade.start;
    const float targetLevel = static_cast<int>(target);
    const float startLevel = static_cast<int>(start);

    unsigned packed = (channelFade.durationWord << 16) |
                      (static_cast<unsigned>(static_cast<int>(start)) & 0xff80u);
    packed &= 0xffffff80u;
    packed |= channelFade.curveBytes[0] & 0x7fu;
    long double spread = static_cast<long double>(targetLevel) - startLevel;
    const unsigned rising = spread < NFS_OBJ(sharedFloatZero) ? 0u : 1u;
    packed ^= ((rising << 7) ^ packed) & 0x80u;

    const unsigned elapsed =
        ::nfs::audio::AudioGroupTimestamp() - channelFade.startedAt;
    long double since = static_cast<int>(elapsed);
    if (static_cast<int>(elapsed) < 0) {
        since += NFS_OBJ(sharedUnsigned32WrapFloat);
    }
    const long double duration = static_cast<int>(packed >> 16);
    const long double progress = since / duration;
    volatile float progressSlot = progress;

    if (progress >= NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
        update.action = Update::Complete;
        update.value = target;
        return;
    }

    float t = progressSlot;
    if ((packed & 0x80u) != 0u) {
        volatile float turned = NFS_OBJ(sharedUnitAndBaseInterface, .unity) - t;
        t = turned;
    }
    long double gain;
    switch (packed & 0x7fu) {
        case 1u:
            gain = static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - t;
            break;
        case 2u:
            gain = static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) -
                   static_cast<long double>(t) * t;
            break;
        case 3u:
            gain = static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / t *
                   NFS_OBJ(rdata_008C613C, .field_00);
            break;
        default:
            gain = NFS_OBJ(earlySharedFloatNegativeOne);
            break;
    }
    const long double base = target < start ? targetLevel : startLevel;
    if (spread < NFS_OBJ(sharedFloatZero)) {
        spread = -spread;
    }
    if (!(gain >= NFS_OBJ(sharedFloatZero))) {
        return;
    }
    if (!(gain <= NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        return;
    }
    update.value = ::nfs::math::IntegerConversion::ToInt32(gain * spread + base);
    update.action = Update::SetValue;
}

void VoiceFadeState::FinishVolume() {
    // Volume completion rereads the target low byte, then retires the track
    // before publishing the signed-byte product to the output voice.
    currentLevelBits = reinterpret_cast<const unsigned char*>(&volumeFade.target)[0];
    volumeFade.start = -1;
    volumeFade.target = -1;
    volumeFade.curveWord = 0xffffu;
    volumeFade.startedAt = 0u;
    const int level = currentLevel * volumePercent;
    SetVolume(level / 100);
}

void VoiceFadeState::FinishChannel(int target) {
    // Channel completion uses the captured target and calls out before clear.
    SetChannel(target);
    channelFade.start = -1;
    channelFade.target = -1;
    channelFade.curveWord = 0xffffu;
    channelFade.startedAt = 0u;
}

void VoiceFadeState::SetVolume(int level) {
    using Set = void NFS_THISCALL(void* voice, int level);
    void* const voice = outputVoice;
    reinterpret_cast<Set**>(*static_cast<void**>(voice))[0x30 / 4](voice, level);
}

void VoiceFadeState::SetChannel(int value) {
    using Set = void NFS_THISCALL(void* voice, unsigned channel, int value);
    void* const voice = outputVoice;
    const unsigned channel = (control >> 28) & 7u;
    reinterpret_cast<Set**>(*static_cast<void**>(voice))[0x40 / 4](voice, channel, value);
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082d820, nfs::audio::VoiceFadeState::StepVolume);
NFS_DIAGNOSTIC_CODE(0x0082d820, nfs::audio::VoiceFadeState::StepVolume);
NFS_BIND_CODE(0x0082d9f0, nfs::audio::VoiceFadeState::StepChannel);
NFS_DIAGNOSTIC_CODE(0x0082d9f0, nfs::audio::VoiceFadeState::StepChannel);
