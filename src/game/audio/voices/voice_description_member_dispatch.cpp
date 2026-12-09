#include "game/audio/voices/voice_member_weight_tables.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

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

}  // namespace

int VoiceDescriptionTable::ApplyIndexedGroupValue(int handle, int value) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    const int group = ValidateHandle_81f7cb(handle);
    if (group < 0) {
        return group;
    }
    int cursor = -1;
    while (NextInGroup(group, &cursor) != 0) {
        DispatchIndexedMembers(cursor, value);
    }
    return group;
}

int VoiceDescriptionTable::ApplyGroupValue(int handle, int value) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0u) {
        return -10;
    }
    const int group = ValidateHandle_81f7cb(handle);
    if (group >= 0) {
        int cursor = -1;
        while (NextInGroup(group, &cursor) != 0) {
            DispatchMembers(cursor, value);
        }
    }
    return group;
}

int VoiceDescriptionTable::DispatchIndexedMembers(int index, int value) {
    unsigned char* const record = Record(index);
    const int count = At<unsigned char>(record, 0x23);
    for (int i = 0; i < count; ++i) {
        ::nfs::CodeAt<void(int, int, int)>(0x00826749u)(
            At<short>(record, 4 + i * 2), i, value);
    }
    return 0;
}

int VoiceDescriptionTable::DispatchMembers(int index, int value) {
    unsigned char* const record = Record(index);
    const int count = At<unsigned char>(record, 0x23);
    for (int i = 0; i < count; ++i) {
        ::nfs::CodeAt<void(int, int)>(0x00826799u)(
            At<short>(record, 4 + i * 2), value);
    }
    return 0;
}

void VoiceDescriptionTable::ApplyMemberWordRow(void* record) {
    const int count = At<unsigned char>(record, 0x23);
    const unsigned char* const row =
        reinterpret_cast<unsigned char*>(::nfs::audio::PrimaryVoiceMemberWeights()) +
        6 * (count + 6 * Global<int>(NFS_AT(bss_009C1FDC)));
    for (int i = 0; i < count; ++i) {
        const int member = At<short>(record, 4 + i * 2);
        At<unsigned short>(Record(member), 0x1c) =
            static_cast<unsigned short>(row[i] << 8);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00821a97, nfs::audio::VoiceDescriptionTable::ApplyIndexedGroupValue);
NFS_DIAGNOSTIC_CODE(0x00821a97, nfs::audio::VoiceDescriptionTable::ApplyIndexedGroupValue);
NFS_BIND_CODE(0x00821aec, nfs::audio::VoiceDescriptionTable::ApplyGroupValue);
NFS_DIAGNOSTIC_CODE(0x00821aec, nfs::audio::VoiceDescriptionTable::ApplyGroupValue);
NFS_BIND_CODE(0x00824f74, nfs::audio::VoiceDescriptionTable::DispatchIndexedMembers);
NFS_DIAGNOSTIC_CODE(0x00824f74, nfs::audio::VoiceDescriptionTable::DispatchIndexedMembers);
NFS_BIND_CODE(0x00824fb3, nfs::audio::VoiceDescriptionTable::DispatchMembers);
NFS_DIAGNOSTIC_CODE(0x00824fb3, nfs::audio::VoiceDescriptionTable::DispatchMembers);
NFS_BIND_CODE(0x00821b41, nfs::audio::VoiceDescriptionTable::ApplyMemberWordRow);
NFS_DIAGNOSTIC_CODE(0x00821b41, nfs::audio::VoiceDescriptionTable::ApplyMemberWordRow);
