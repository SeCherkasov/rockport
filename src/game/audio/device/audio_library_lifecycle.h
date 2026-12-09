#pragma once

#include <cstddef>

namespace nfs::audio {
// Only the per-voice gain-array field is interpreted here. The record stride
// and the remaining bytes belong to the existing voice operations.
struct __attribute__((may_alias)) AudioLibraryVoiceRecord {
    unsigned char unk_00[0x64];
    unsigned gainArray;
    unsigned char unk_68[0x28];
};
static_assert(sizeof(AudioLibraryVoiceRecord) == 0x90);
static_assert(offsetof(AudioLibraryVoiceRecord, gainArray) == 0x64);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AudioLibraryVoiceRecord* audioLibraryVoiceTable
    __asm__("audioLibraryVoiceTable");
#endif

[[gnu::always_inline]] inline AudioLibraryVoiceRecord*& AudioLibraryVoiceTable() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return audioLibraryVoiceTable;
#else
    return *reinterpret_cast<AudioLibraryVoiceRecord**>(0x009c21f4u);
#endif
}

class AudioLibraryLifecycle final {
public:
    static int Start(void* arena, int bytes);
    static int Shutdown();
    static int BuildVoiceTables();
private:
    static int StartIncoming(volatile unsigned* input);
};
}  // namespace nfs::audio
