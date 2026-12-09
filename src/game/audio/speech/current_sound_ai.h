#pragma once

#include <cstddef>

namespace nfs::audio {

struct Class_008B24E4;

// The constructor at 0x007200C0 publishes this instance.
struct SoundAISlot {
    Class_008B24E4* current;
    unsigned char unk_04[12];
};
static_assert(offsetof(SoundAISlot, current) == 0);
static_assert(sizeof(SoundAISlot) == 0x10);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SoundAISlot soundAISlot __asm__("soundAISlot");
#endif

[[gnu::always_inline]] inline Class_008B24E4*& CurrentSoundAI() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return soundAISlot.current;
#else
    return reinterpret_cast<SoundAISlot*>(0x00993cc8u)->current;
#endif
}

}  // namespace nfs::audio
