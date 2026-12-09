#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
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

void PublishLevel(unsigned char* entry, int level) {
    // The first m32 publication retains the wide x87 value for the second
    // multiplication. There is no floating-point argument or return handoff.
    asm volatile(
        "fildl %[level]\n\t"
        "fmuls %[scale]\n\t"
        "fsts 0x38(%[entry])\n\t"
        "fmuls %[second]\n\t"
        "fstps 0x48(%[entry])"
        :
        : [level] "m"(level), [entry] "r"(entry),
          [scale] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedSigned16NormalizationScale))),
          [second] "m"(*reinterpret_cast<const float*>(NFS_ADDR(AudioVoiceLaneState().levelScale)))
        : "memory", "st");
}

unsigned MirrorFollowers(unsigned char* entry) {
    const unsigned char* cursor = entry + 4;
    unsigned done = 0;
    unsigned count;
    do {
        const int index = Read<short>(cursor, 0);
        const unsigned first = Read<unsigned>(entry, 0x38);
        // A previous callback may have replaced the table. The source row and
        // follower cursor remain held, while each destination uses the new base.
        auto* target = reinterpret_cast<unsigned char*>(
            CurrentTable() + static_cast<unsigned>(index) * 0x90u);
        nfs::StoreWord(target, 0x38, first);
        nfs::StoreWord(target, 0x48, Read<unsigned>(entry, 0x48));
        VoiceDescriptionTable::PublishSlots(index);
        count = Read<unsigned char>(entry, 0x23);
        ++done;
        cursor += 2;
    } while (done < count);
    return count;
}
}  // namespace

unsigned VoiceDescriptionTable::SetChannelLevelRaw(unsigned channel, int level) {
    auto* entry = reinterpret_cast<unsigned char*>(CurrentTable() + channel * 0x90u);
    const unsigned rawReply = level < 0 ? channel : 0x7fffu;
    if (level < 0) level = 0;
    else if (level > 0x7fff) level = 0x7fff;

    const unsigned initialCount = Read<unsigned char>(entry, 0x23);
    PublishLevel(entry, level);
    if (initialCount == 0) return rawReply;
    return MirrorFollowers(entry);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0081a02f, nfs::audio::VoiceDescriptionTable::SetChannelLevelRaw);
NFS_DIAGNOSTIC_CODE(0x0081a02f, nfs::audio::VoiceDescriptionTable::SetChannelLevelRaw);
