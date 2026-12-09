#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
unsigned CallHandler_81f2f1(unsigned index, unsigned value);
int Notify_81ef3e(int index);

namespace {

template<class T>
T Read(const void* base, unsigned offset = 0) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

unsigned char* Description(int index) {
    const auto* base = Read<unsigned char*>(
        reinterpret_cast<const void*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())));
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) +
                                           static_cast<unsigned>(index) * 0x90u);
}

bool Ready() {
    return Read<unsigned char>(reinterpret_cast<const void*>(NFS_ADDR(AudioCallbackState().library.ready))) != 0;
}

void WriteMemberBytes(unsigned char* record, int value) {
    const unsigned char* member = record + 4;
    int step = 0;
    do {
        const int owner = Read<short>(member);
        Description(owner)[0x5f] = static_cast<unsigned char>(value);
        VoiceDescriptionTable::PublishSlots(owner);
        ++step;
        member += 2;
    } while (step < record[0x23]);
}

void WriteSingleFollowerWords(unsigned char* record, int index,
                              int offset, int clamped) {
    unsigned sum = static_cast<unsigned short>(
        Read<unsigned short>(record, 0x50) + Read<unsigned short>(record, 0x4c));
    const short value = static_cast<short>(clamped);
    __builtin_memcpy(record + 0x1e, &value, sizeof value);
    sum += static_cast<unsigned>(offset);
    unsigned short word = static_cast<unsigned short>(sum);
    __builtin_memcpy(record + 0x1c, &word, sizeof word);
    if (Read<int>(reinterpret_cast<const void*>(NFS_AT(bss_009C1FDC))) == 0) {
        word = 0;
        __builtin_memcpy(record + 0x1c, &word, sizeof word);
    }
    VoiceDescriptionTable::ReloadBackingLevelsRaw(index);
}

struct Claimants {
    int winner = -1;
    int count = 0;
};

Claimants FindClaimants(unsigned char* table, int group) {
    Claimants found;
    int step = 0;
    if (Read<short>(reinterpret_cast<const void*>(NFS_ADDR(AudioCallbackState().library.voiceCount))) > 0) {
        unsigned char* entry = table;
        do {
            if (entry[0x26] == group && Read<int>(entry) >= 0 && entry[0x6d] != 0) {
                ++found.count;
                if (entry[0x27] != 0) {
                    found.winner = step;
                }
            }
            ++step;
            entry += 0x90;
        } while (step < Read<short>(reinterpret_cast<const void*>(NFS_ADDR(AudioCallbackState().library.voiceCount))));
    }
    return found;
}

void RetirePairedClaims(unsigned char* self, int winner) {
    self[0x6d] = 0;
    self[0x26] = 0;
    self[0x27] = 0;
    StoreWord(self, 0x2c,
              Read<unsigned>(reinterpret_cast<const void*>(NFS_ADDR(AudioCallbackState().library.serviceTicks))));
    Description(winner)[0x6d] = 0;
    Description(winner)[0x26] = 0;
    Description(winner)[0x27] = 0;
    const unsigned stamp = Read<unsigned>(
        reinterpret_cast<const void*>(NFS_ADDR(AudioCallbackState().library.serviceTicks)));
    StoreWord(Description(winner), 0x2c, stamp);
}

}  // namespace

int VoiceDescriptionTable::LargestMemberPosition(int row, int count) {
    int best = -1;
    int index = -1;
    if (count > 0) {
        const unsigned char* cursor = Description(row) + 4;
        int step = 0;
        do {
            const int value = Read<short>(cursor);
            if (value > best) {
                best = value;
                index = step;
            }
            ++step;
            cursor += 2;
        } while (step < count);
    }
    return index;
}

int VoiceDescriptionTable::SetGroupMemberByte(int handle, int value) {
    if (!Ready()) {
        return -10;
    }
    const int group = ValidateHandle_81f7cb(handle);
    if (group < 0) {
        return group;
    }
    int cursor = -1;
    while (NextInGroup(group, &cursor) != 0) {
        unsigned char* const record = Description(cursor);
        if (record[0x23] != 0) {
            WriteMemberBytes(record, value);
        }
    }
    return group;
}

int VoiceDescriptionTable::DispatchGroupArgument(int handle, int argument) {
    if (!Ready()) {
        return -10;
    }
    const int group = ValidateHandle_81f7cb(handle);
    if (group < 0) {
        return group;
    }
    int cursor = -1;
    while (NextInGroup(group, &cursor) != 0) {
        CallHandler_81f2f1(static_cast<unsigned>(cursor), static_cast<unsigned>(argument));
    }
    return group;
}

int VoiceDescriptionTable::SetGroupSingleFollowerWords(int handle, int offset, int value) {
    if (!Ready()) {
        return -10;
    }
    int clamped = value;
    if (clamped < -0x4000) {
        clamped = -0x4000;
    } else if (clamped > 0x3fff) {
        clamped = 0x3fff;
    }
    const int group = ValidateHandle_81f7cb(handle);
    if (group < 0) {
        return group;
    }
    int cursor = -1;
    while (NextInGroup(group, &cursor) != 0) {
        unsigned char* const record = Description(cursor);
        if (record[0x23] != 1) {
            continue;
        }
        WriteSingleFollowerWords(record, cursor, offset, clamped);
    }
    return group;
}

int VoiceDescriptionTable::StopGroup(int handle) {
    if (!Ready()) {
        return -10;
    }
    const int group = ValidateHandle_81f7cb(handle);
    if (group < 0) {
        return group;
    }
    int cursor = -1;
    while (NextInGroup(group, &cursor) != 0) {
        Notify_81ef3e(cursor);
    }
    return group;
}

void VoiceDescriptionTable::SettleGroupClaim(int index) {
    unsigned char* const table = Read<unsigned char*>(
        reinterpret_cast<const void*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())));
    unsigned char* const self = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(table) + static_cast<unsigned>(index) * 0x90u);
    const int group = self[0x26];
    if (group != 0) {
        const Claimants found = FindClaimants(table, group);
        if (found.count != 1) {
            unsigned char* const other = reinterpret_cast<unsigned char*>(
                reinterpret_cast<unsigned>(table) + static_cast<unsigned>(found.winner) * 0x90u);
            const unsigned char state = other[0x6d];
            if (state == 2 && index != found.winner && found.count == 2) {
                RetirePairedClaims(self, found.winner);
                return;
            }
            if (state == 1 && index == found.winner) {
                other[0x6d] = 2;
                return;
            }
        }
    }
    self[0x27] = 0;
    self[0x26] = 0;
    self[0x6d] = 0;
    StoreWord(self, 0x2c,
              Read<unsigned>(reinterpret_cast<const void*>(NFS_ADDR(AudioCallbackState().library.serviceTicks))));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081dab6, nfs::audio::VoiceDescriptionTable::LargestMemberPosition);
NFS_DIAGNOSTIC_CODE(0x0081dab6, nfs::audio::VoiceDescriptionTable::LargestMemberPosition);
NFS_BIND_CODE(0x0081e3cb, nfs::audio::VoiceDescriptionTable::SetGroupMemberByte);
NFS_DIAGNOSTIC_CODE(0x0081e3cb, nfs::audio::VoiceDescriptionTable::SetGroupMemberByte);
NFS_BIND_CODE(0x0081e469, nfs::audio::VoiceDescriptionTable::DispatchGroupArgument);
NFS_DIAGNOSTIC_CODE(0x0081e469, nfs::audio::VoiceDescriptionTable::DispatchGroupArgument);
NFS_BIND_CODE(0x0081e557, nfs::audio::VoiceDescriptionTable::SetGroupSingleFollowerWords);
NFS_DIAGNOSTIC_CODE(0x0081e557, nfs::audio::VoiceDescriptionTable::SetGroupSingleFollowerWords);
NFS_BIND_CODE(0x0081f39d, nfs::audio::VoiceDescriptionTable::StopGroup);
NFS_DIAGNOSTIC_CODE(0x0081f39d, nfs::audio::VoiceDescriptionTable::StopGroup);
NFS_BIND_CODE(0x0081f6c3, nfs::audio::VoiceDescriptionTable::SettleGroupClaim);
NFS_DIAGNOSTIC_CODE(0x0081f6c3, nfs::audio::VoiceDescriptionTable::SettleGroupClaim);
