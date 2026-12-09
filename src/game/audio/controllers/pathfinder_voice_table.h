#pragma once

#include <cstddef>

namespace nfs::audio {
struct PathfinderVoice;

namespace pathfinder_voices {
inline constexpr unsigned kVoiceCount = 4;

// The slots borrow voices from the controller's callers. The pursuit music
// selector follows the four slots, as in the native table.
struct __attribute__((may_alias)) VoiceTable {
    PathfinderVoice* voices[kVoiceCount];
    unsigned pursuitMusicSelector;
    unsigned char unk_14[4];
};

static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4);
static_assert(offsetof(VoiceTable, pursuitMusicSelector) == 0x10);
static_assert(sizeof(VoiceTable) == 0x18);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern VoiceTable voiceTable;
#endif

inline VoiceTable& Table() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return voiceTable;
#else
    return *reinterpret_cast<VoiceTable*>(0x009121d8u);
#endif
}

inline unsigned SlotAddress(unsigned index) {
    // Several native entries compute the address without testing the index.
    return reinterpret_cast<unsigned>(&Table().voices[0]) + index * sizeof(PathfinderVoice*);
}

inline PathfinderVoice* volatile& Slot(unsigned index) {
    return *reinterpret_cast<PathfinderVoice* volatile*>(SlotAddress(index));
}

inline unsigned& PursuitMusicSelector() { return Table().pursuitMusicSelector; }
} // namespace pathfinder_voices
} // namespace nfs::audio
