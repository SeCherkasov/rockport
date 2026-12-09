#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/sound_playback_device.h"
#include "game/audio/streams/stream_callback_registry.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void ServiceVoiceRecords_81bb45();
void NotifyTick_81bb18();

namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The existing FISTP conversion observes the current x87 control word.
int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

// The full clock/round/wrap chain stays within this stage; only the integer
// frame budget is returned to the pump.
int RefillMixBudget() {
    auto& state = PlaybackState();
    state.mixTicks = state.mixTicks + 1;
    ServiceVoiceRecords_81bb45();
    Global<float>(NFS_ADDR(AudioVoiceLaneState().playback.mixClock)) += NFS_OBJ(bss_009C200C);
    Global<int>(NFS_AT(bss_009C1B58)) = RoundToInt(Global<float>(NFS_ADDR(AudioVoiceLaneState().playback.mixClock)));
    if (Global<float>(NFS_ADDR(AudioVoiceLaneState().playback.mixClock)) > NFS_OBJ(sharedFloatThirty)) {
        Global<float>(NFS_ADDR(AudioVoiceLaneState().playback.mixClock)) -= NFS_OBJ(sharedFloatThirty);
    }
    NotifyTick_81bb18();
    const int ticks = state.mixTicks;
    int pending = (static_cast<int>(Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.rate))) *
                   ticks) / 100;
    pending -= state.mixPosition;
    pending &= 0xffffff0;
    state.mixPosition = state.mixPosition + pending;
    if (ticks > 0x7530) {
        state.mixTicks = 0;
        state.mixPosition = 0;
    }
    return pending;
}
}  // namespace

int SoundPlaybackDevice::PlayCursorMilliseconds() {
    const auto& state = PlaybackState();
    if (state.device == nullptr) {
        return 0;
    }
    unsigned position = 0u;
    void* const buffer = state.secondary;
    const int got = At<int NFS_STDCALL (*)(void*, unsigned*, unsigned*)>(
        At<void*>(buffer, 0), 0x10)(buffer, &position, nullptr);
    if (got < 0) {
        return 0;
    }
    const unsigned step = Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.firstChannels)) +
                          Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.secondChannels));
    const unsigned frames = (position >> 1) / step;
    int behind = __builtin_bit_cast(int, static_cast<unsigned>(state.writtenFrame)) - static_cast<int>(frames);
    if (behind < 0) {
        behind += __builtin_bit_cast(int, static_cast<unsigned>(state.bufferFrames));
    }
    return (behind * 0x3e8) / static_cast<int>(Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.rate)));
}

void SoundPlaybackDevice::PumpMix(int* cursor, int frames) {
    int position = *cursor;
    int left = frames;
    while (left > 0) {
        int pending = PlaybackState().pendingFrames;
        if (pending <= 0) {
            pending = RefillMixBudget();
        }
        const int step = pending < left ? pending : left;
        PlaybackState().pendingFrames = pending - step;
        ::nfs::CodeAt<void(int*, int)>(0x008233bcu)(&position, step);
        left -= step;
        ::nfs::audio::StreamCallbackRegistry::DispatchPending();
        const int width = Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.secondChannels)) +
                          Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.firstChannels));
        position += width * step * 2;
    }
    *cursor = position;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082042b, nfs::audio::SoundPlaybackDevice::PlayCursorMilliseconds);
NFS_DIAGNOSTIC_CODE(0x0082042b, nfs::audio::SoundPlaybackDevice::PlayCursorMilliseconds);
NFS_BIND_CODE(0x0082049e, nfs::audio::SoundPlaybackDevice::PumpMix);
NFS_DIAGNOSTIC_CODE(0x0082049e, nfs::audio::SoundPlaybackDevice::PumpMix);
