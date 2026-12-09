#pragma once
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/sound_playback_device.h"
#include "game/audio/mixer/mixer_thread_service.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::playback_detail {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
inline int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
inline volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
inline volatile SoundPlaybackState& State() {
    return PlaybackState();
}
inline volatile SoundPlaybackTiming& Timing() {
    return AudioVoiceLaneState().playback;
}
inline volatile MixerThreadFlags& Worker() {
    return *reinterpret_cast<volatile MixerThreadFlags*>(NFS_AT(bss_009C2010));
}
inline volatile AudioSettingsFormat& Layout() {
    return AudioSettingsState().page.format;
}
inline float Constant(unsigned address) {
    return *reinterpret_cast<volatile Float*>(address);
}
inline unsigned Table(void* object) { return WordAt(reinterpret_cast<unsigned>(object)); }
template<class Fn> inline Fn* Method(unsigned table, unsigned offset) {
    return reinterpret_cast<Fn*>(WordAt(table + offset));
}
inline void** Output(void* volatile& cell) { return const_cast<void**>(&cell); }
} // namespace nfs::audio::playback_detail
