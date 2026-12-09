#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T>
T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

unsigned CurrentTable() {
    return Read<unsigned>(reinterpret_cast<const void*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())), 0);
}

unsigned char* Record(int index) {
    return reinterpret_cast<unsigned char*>(
        CurrentTable() + static_cast<unsigned>(index) * 0x90u);
}

int Clamp(int value, int minimum, int maximum) {
    if (value < minimum) return minimum;
    return value > maximum ? maximum : value;
}

void StoreHalfWord(void* record, unsigned offset, int value) {
    const unsigned short word = static_cast<unsigned short>(value);
    __builtin_memcpy(static_cast<unsigned char*>(record) + offset, &word,
                     sizeof word);
}
}  // namespace

int VoiceDescriptionTable::SetScaleWord(int index, int value) {
    StoreHalfWord(Record(index), 0x8e, Clamp(value, 0, 0xffff));
    return RetuneMembers(index);
}

int VoiceDescriptionTable::SetSignedWord1e(int index, int value) {
    StoreHalfWord(Record(index), 0x1e, Clamp(value, -0x4000, 0x3fff));
    return ReloadBackingLevelsRaw(index);
}

unsigned VoiceDescriptionTable::SetSingleFollowerWordRaw(int index, int value) {
    auto* const record = Record(index);
    if (Read<unsigned char>(record, 0x23) != 1)
        return reinterpret_cast<unsigned>(record);
    StoreHalfWord(record, 0x1c, value);
    return static_cast<unsigned>(ReloadBackingLevelsRaw(index));
}

unsigned VoiceDescriptionTable::NotifyClamped(int index, int value) {
    return NotifyBackingVoiceRaw(index, static_cast<unsigned>(Clamp(value, 0, 0xffff)));
}

void VoiceDescriptionTable::SpreadGroupLevel(int index, int value) {
    auto* const leader = Record(index);
    const unsigned char level = static_cast<unsigned char>(Clamp(value, 0, 0x7fff) >> 8);
    for (unsigned done = 0; done < Read<unsigned char>(leader, 0x23); ++done) {
        const int voice = Read<short>(leader, 4 + done * 2u);
        Record(voice)[0x5f] = level;
        PublishSlots(voice);
    }
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x00819fbd, nfs::audio::VoiceDescriptionTable::SetScaleWord);
NFS_DIAGNOSTIC_CODE(0x00819fbd, nfs::audio::VoiceDescriptionTable::SetScaleWord);
NFS_BIND_CODE(0x0081a0d3, nfs::audio::VoiceDescriptionTable::SetSignedWord1e);
NFS_DIAGNOSTIC_CODE(0x0081a0d3, nfs::audio::VoiceDescriptionTable::SetSignedWord1e);
NFS_BIND_CODE(0x0081a0ac, nfs::audio::VoiceDescriptionTable::SetSingleFollowerWordRaw);
NFS_DIAGNOSTIC_CODE(0x0081a0ac, nfs::audio::VoiceDescriptionTable::SetSingleFollowerWordRaw);
NFS_BIND_CODE(0x0081a18a, nfs::audio::VoiceDescriptionTable::NotifyClamped);
NFS_DIAGNOSTIC_CODE(0x0081a18a, nfs::audio::VoiceDescriptionTable::NotifyClamped);
NFS_BIND_CODE(0x0081a1ae, nfs::audio::VoiceDescriptionTable::SpreadGroupLevel);
NFS_DIAGNOSTIC_CODE(0x0081a1ae, nfs::audio::VoiceDescriptionTable::SpreadGroupLevel);
