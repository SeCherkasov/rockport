#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

// Installed callback word at 0x009C296C: cdecl with two stack words.
using AnnounceFn = void(void* record, int reason);

// The record's own length, as the original spells it at 0x0082C585: the byte at
// +0x0F counted three times and then four, which is twelve bytes an entry over
// a twenty-byte head.
inline unsigned RecordSize(void* record) {
    return 0x14u + 12u * At<unsigned char>(record, 0xf);
}

}  // namespace

void AudioGroupRegistry::AnnounceExternalRecordRemoval(void* record, int reason) {
    AnnounceFn* const announce = Global<AnnounceFn*>(NFS_AT(bss_009C296C));
    // 0x0082C620: the flag word is masked down to its top fourteen bits and
    // shifted up eleven, and the branch is on the sign -- that is the bit
    // at 0x00100000 and nothing else. Written out the way the original
    // computes it rather than as the bit test it amounts to.
    if (announce != nullptr &&
        static_cast<int>((At<unsigned>(record, 0x10) & 0xfffc0000u) << 11) <
            0) {
        announce(record, reason);
    }
}

void AudioGroupRegistry::RelocateArenaRecordReferences(
    unsigned char* record, unsigned char* low, unsigned char* high, unsigned size) {
    // The run is walked by byte offset, from +0xC0 through +0x100 inclusive --
    // seventeen slots, the same seventeen the registry searches. The last of
    // them sits exactly on the front of the arena.
    unsigned char* watermark = low;
    for (unsigned offset = 0xc0u; offset <= 0x100u; offset += 4u) {
        unsigned char* const head =
            static_cast<unsigned char*>(Global<void*>(::nfs::audio::ActiveBankAddress()));
        unsigned char* const entry = At<unsigned char*>(head, offset);
        if (entry <= record || entry >= high) {
            continue;
        }

        unsigned char* const moved = entry - size;
        AudioGroupRegistry::ReplaceRecordReferences(entry, moved);

        // 0x0082C5E7 skips the step when the mark is already past the record,
        // so the mark only ever walks forward over records that stayed inside
        // the arena.
        if (watermark <= moved) {
            watermark = moved + RecordSize(moved);
        }
    }
}

// 0x0082C560, 230 bytes, plain `ret` at 0x0082C613 and 0x0082C645 -- cdecl, and
// its three call sites all clean two words with `add esp,0x8` and none of them
// reads eax afterwards, so nothing comes back.
//
// The slide at 0x0082C5B1 is the original's own `rep movsd` followed by a
// `rep movsb` tail, so it is written with CopyBlock rather than as a loop: at
// -O3 a loop becomes a call to memmove, and the original makes no call there.
// Its length is measured from the record to the end of the arena, which means
// the read runs one record's worth past the end -- that overshoot is the
// original's and is kept, because the bytes it drags in are the ones the arena
// ends up holding.
//
// The head is read out of 0x009C2964 again on every turn of the loop
// (0x0082C5C4) while the two ends of the arena are the ones taken before the
// slide. That is not tidiness on the original's part and it is not folded here:
// the entries are fetched through the global, the bounds are not.
void AudioGroupRegistry::RemoveRecordAt(int slot, int reason) {
    unsigned char* const group =
        static_cast<unsigned char*>(Global<void*>(::nfs::audio::ActiveBankAddress()));
    unsigned char* const record =
        At<unsigned char*>(group, 0xc0u + static_cast<unsigned>(slot) * 4u);
    unsigned char* const low = group + 0x100;
    unsigned char* const high = group + 0x1100;
    const unsigned size = RecordSize(record);

    if (record < low || record >= high) {
        AnnounceExternalRecordRemoval(record, reason);
        AudioGroupRegistry::RemoveRecordReferences(record);
        return;
    }

    ::nfs::CopyBlock(record, record + size,
                     static_cast<unsigned>(high - record));

    RelocateArenaRecordReferences(record, low, high, size);

    AudioGroupRegistry::RemoveRecordReferences(record);
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082c560, nfs::audio::AudioGroupRegistry::RemoveRecordAt);
NFS_DIAGNOSTIC_CODE(0x0082c560, nfs::audio::AudioGroupRegistry::RemoveRecordAt);
