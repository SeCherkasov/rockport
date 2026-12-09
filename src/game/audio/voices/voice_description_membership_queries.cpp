#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/sound_settings_page.h"
#include "game/audio/voices/voice_description_table.h"

#include "core/hook.h"
#include "core/original.h"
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
}  // namespace

// The range provider may replace the table; hold its base only after the call.
int VoiceDescriptionTable::CountActiveInRange(int key) {
    unsigned first = 0u;
    unsigned last = 0u;
    SoundSettingsPage::ReadIndexRange(key, &first, &last);
    int activeCount = 0;
    if (static_cast<int>(first) >= static_cast<int>(last)) {
        return 0;
    }
    const unsigned char* walk =
        Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + first * 0x90 + 0x6d;
    int remaining = static_cast<int>(last - first);
    do {
        if (*walk != 0) {
            ++activeCount;
        }
        walk += 0x90;
    } while (--remaining != 0);
    return activeCount;
}

// Parent links are signed record indices; only five member words are searched.
int VoiceDescriptionTable::PositionInParent(int index) {
    unsigned char* const table = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
    const unsigned short parent =
        At<unsigned short>(table + index * 0x90, 0x28);
    if (parent == 0xffffu) {
        return 0;
    }
    const unsigned char* members =
        table + static_cast<short>(parent) * 0x90 + 6;
    int position = 1;
    do {
        if (*reinterpret_cast<const short*>(members) == index) {
            return position;
        }
        ++position;
        members += 2;
    } while (position < 6);
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082181c, nfs::audio::VoiceDescriptionTable::CountActiveInRange);
NFS_DIAGNOSTIC_CODE(0x0082181c, nfs::audio::VoiceDescriptionTable::CountActiveInRange);
NFS_BIND_CODE(0x00822494, nfs::audio::VoiceDescriptionTable::PositionInParent);
NFS_DIAGNOSTIC_CODE(0x00822494, nfs::audio::VoiceDescriptionTable::PositionInParent);
