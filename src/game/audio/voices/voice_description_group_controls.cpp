#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/voice_player_playback.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void RefreshRecordLevel(unsigned index);
}
namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);

namespace {

template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Record(int index) {
    return Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + index * 0x90;
}

// Keep the scaled level and all member comparisons/stores in one operation.
void UpdateGroupMemberLevels(int group, int amount) {
    const float level = static_cast<float>(amount) * NFS_OBJ(earlySharedFloatOneOver127);
    int cursor = -1;
    while (VoiceDescriptionTable::NextInGroup(group, &cursor) != 0) {
        unsigned char* const owner = Record(cursor);
        const int count = At<unsigned char>(owner, 0x23);
        for (int i = 0; i < count; ++i) {
            const int member = At<short>(owner, 4 + 2 * i);
            unsigned char* const slot = Record(member);
            At<float>(slot, 0x30) = 0.0f;
            if (level != At<float>(slot, 0x38)) {
                At<float>(slot, 0x38) = level;
                math::RefreshRecordLevel(static_cast<unsigned>(member));
                VoiceDescriptionTable::PublishSlots(member);
            }
        }
    }
}

int ClampGroupRate(int rate) {
    if (rate > 0x2000) {
        return 0x2000;
    }
    if (rate < 0x800) {
        return 0x800;
    }
    return rate;
}

}  // namespace

int VoiceDescriptionTable::SetGroupLevel(int handle, int amount) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    const int group = ValidateHandle_81f7cb(handle);
    if (group < 0) {
        return group;
    }
    UpdateGroupMemberLevels(group, amount);
    return group;
}

int VoiceDescriptionTable::SetGroupRate(int handle, int rate) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    const int clamped = ClampGroupRate(rate);
    const int group = ValidateHandle_81f7cb(handle);
    if (group < 0) {
        return 0;
    }
    int cursor = -1;
    while (NextInGroup(group, &cursor) != 0) {
        At<unsigned short>(Record(cursor), 0x6e) =
            static_cast<unsigned short>(clamped);
        VoicePlayerPlayback::Notify(cursor, static_cast<unsigned>(clamped));
    }
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081d7ef, nfs::audio::VoiceDescriptionTable::SetGroupLevel);
NFS_DIAGNOSTIC_CODE(0x0081d7ef, nfs::audio::VoiceDescriptionTable::SetGroupLevel);
NFS_BIND_CODE(0x00822153, nfs::audio::VoiceDescriptionTable::SetGroupRate);
NFS_DIAGNOSTIC_CODE(0x00822153, nfs::audio::VoiceDescriptionTable::SetGroupRate);
