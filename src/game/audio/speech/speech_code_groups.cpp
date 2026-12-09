#include "game/audio/speech/speech_eventhistory.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/audio/speech/speech_code_groups.h"
#include "game/audio/speech/speech_code_group_lists.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <climits>
#include <cstddef>
namespace nfs::audio {
namespace {
typedef unsigned Word __attribute__((may_alias));
struct __attribute__((may_alias)) CodeEntry {
    unsigned unk_00[2];
    volatile unsigned code;
};
static_assert(offsetof(CodeEntry, code) == 8);

bool ContainsInList(unsigned code, Address firstSlot) {
    const unsigned begin = *reinterpret_cast<const volatile Word*>(firstSlot);
    if (begin == 0) return false;
    auto* const endSlot = reinterpret_cast<const volatile Word*>(firstSlot + sizeof(Word));
    const unsigned firstEnd = *endSlot;
    if ((__builtin_bit_cast(int, firstEnd - begin) >> 2) == 0) return false;
    const unsigned end = *endSlot;
    for (unsigned cursor = begin; cursor != end; cursor += sizeof(Word)) {
        const unsigned entry = *reinterpret_cast<const volatile Word*>(cursor);
        if (reinterpret_cast<const CodeEntry*>(entry)->code == code) return true;
    }
    return false;
}
}  // namespace

unsigned char SpeechCodeGroups::Contains(unsigned code, int group) {
    // All original calls request the four-list search (group 4).
    if (group == 4) {
        for (unsigned index = 0; index < SpeechCodeGroupListCount; ++index) {
            if (ContainsInList(code, SpeechCodeGroupFirstSlot(index))) return 1;
        }
        return 0;
    }

    if (static_cast<unsigned>(group) < SpeechCodeGroupListCount) {
        return ContainsInList(code, SpeechCodeGroupFirstSlot(group));
    }
    // The two exercised edge groups read these separate owners. Keep the
    // original words even when the objects no longer border the four lists.
    if (group == -1) {
        return ContainsInList(code, NFS_ADDR(SharedSpeechHistory().unk_10[0xc5c]));
    }
    if (group == 5) {
        return ContainsInList(code, NFS_ADDR(SharedSpeechHashes().count));
    }
    return 0;
}
}
NFS_BIND_CODE(0x00709d00, nfs::audio::SpeechCodeGroups::Contains);
NFS_DIAGNOSTIC_CODE(0x00709d00, nfs::audio::SpeechCodeGroups::Contains);
