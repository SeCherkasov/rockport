#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>
namespace nfs::audio {
namespace {
typedef unsigned Word __attribute__((may_alias));
struct __attribute__((may_alias)) Description {
    volatile int leading;
    unsigned char unk_04[0x22];
    volatile unsigned char group;
    unsigned char unk_27;
    volatile short link;
    unsigned char unk_2a[0x43];
    volatile unsigned char ready;
    unsigned char unk_6e[0x22];
};
struct __attribute__((may_alias)) DataHeader {
    unsigned unk_00[2];
    volatile unsigned firstBytes;
    volatile unsigned secondBytes;
};
static_assert(sizeof(Description) == 0x90);
static_assert(offsetof(Description, group) == 0x26 && offsetof(Description, link) == 0x28);
static_assert(offsetof(Description, ready) == 0x6d);
static_assert(offsetof(DataHeader, secondBytes) == 0x0c);
Description& Row(unsigned index) {
    const unsigned table = *reinterpret_cast<volatile Word*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
    return *reinterpret_cast<Description*>(table + index * 0x90u);
}
}
int VoiceDescriptionTable::DataBytes(int index) {
    if (*reinterpret_cast<volatile unsigned char*>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) return -10;
    const unsigned table = *reinterpret_cast<volatile Word*>(NFS_AT(bss_009C21F8));
    const unsigned entry = *reinterpret_cast<volatile Word*>(table + static_cast<unsigned>(index) * 8u);
    auto& header = *reinterpret_cast<DataHeader*>(entry);
    const unsigned second = header.secondBytes;
    const unsigned first = header.firstBytes;
    return __builtin_bit_cast(int, second + first);
}
int VoiceDescriptionTable::NextInGroup(int index, int* cursor) {
    const unsigned group = Row(static_cast<unsigned>(index)).group;
    auto& position = *reinterpret_cast<volatile Word*>(cursor);
    if (group == 0) {
        if (__builtin_bit_cast(int, position) >= 0) return 0;
        position = static_cast<unsigned>(index);
        return 1;
    }
    for (;;) {
        position = position + 1u;
        const int count = *reinterpret_cast<volatile short*>(NFS_ADDR(AudioCallbackState().library.voiceCount));
        if (__builtin_bit_cast(int, position) >= count) return 0;
        const unsigned next = position;
        auto& row = Row(next);
        if (row.group != group) continue;
        if (row.ready != 1) continue;
        if (row.leading >= 0) return 1;
    }
}
int VoiceDescriptionTable::LinkedOrSelf(int index) {
    const int link = Row(static_cast<unsigned>(index)).link;
    return link == -1 ? index : link;
}
}
NFS_BIND_CODE(0x0082221f, nfs::audio::VoiceDescriptionTable::DataBytes);
NFS_DIAGNOSTIC_CODE(0x0082221f, nfs::audio::VoiceDescriptionTable::DataBytes);
NFS_BIND_CODE(0x008223c3, nfs::audio::VoiceDescriptionTable::NextInGroup);
NFS_DIAGNOSTIC_CODE(0x008223c3, nfs::audio::VoiceDescriptionTable::NextInGroup);
NFS_BIND_CODE(0x00822476, nfs::audio::VoiceDescriptionTable::LinkedOrSelf);
NFS_DIAGNOSTIC_CODE(0x00822476, nfs::audio::VoiceDescriptionTable::LinkedOrSelf);
