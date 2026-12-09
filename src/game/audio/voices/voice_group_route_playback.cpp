#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/voices/voice_group_playback.h"
#include "game/audio/voices/voice_player_playback.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned MatchingRouteBits(unsigned entry, unsigned mask) {
    unsigned primary = entry & 0x70cu;
    if ((mask & 0x70cu) != 0u) {
        primary &= mask;
        if (primary == 0u) {
            return 0;
        }
    }
    const unsigned secondary = entry & 0x60u;
    if ((mask & 0x60u) == 0u) {
        return primary | secondary;
    }
    const unsigned required = mask & secondary;
    return required != 0u ? primary | required : 0u;
}
}  // namespace

int VoiceGroupPlayback::SelectNextRoute(int* cursor, void* record) {
    if (*cursor >= static_cast<int>(Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.markerCount)))) {
        return 0;
    }
    int index = *cursor;
    for (;;) {
        const unsigned entry =
            reinterpret_cast<unsigned short*>(NFS_ADDR(AudioSettingsState().page.format.markers[0]))[index];
        const unsigned mask = At<unsigned short>(record, 0x18);
        const unsigned matched = MatchingRouteBits(entry, mask);
        if (matched != 0u) {
            ++*cursor;
            return static_cast<int>(matched);
        }
        ++index;
        *cursor = index;
        if (index >= static_cast<int>(Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.markerCount)))) {
            return 0;
        }
    }
}

int VoiceGroupPlayback::StartSelectedVoice(int, int index, int rate, int left,
                                           int right, int, void* source) {
    int levels[6]{};
    int places[6]{};
    unsigned char* const record =
        Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + index * 0x90;
    At<unsigned short>(record, 0x6e) = static_cast<unsigned short>(rate);
    const int count = At<unsigned char>(source, 7);
    return VoicePlayerPlayback::Start(
        index, -1, -1, 0, 0, left, right, levels, places,
        static_cast<unsigned char*>(source) + 0x18, 0, count);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008224de, nfs::audio::VoiceGroupPlayback::StartSelectedVoice);
NFS_DIAGNOSTIC_CODE(0x008224de, nfs::audio::VoiceGroupPlayback::StartSelectedVoice);
NFS_BIND_CODE(0x00822548, nfs::audio::VoiceGroupPlayback::SelectNextRoute);
NFS_DIAGNOSTIC_CODE(0x00822548, nfs::audio::VoiceGroupPlayback::SelectNextRoute);
