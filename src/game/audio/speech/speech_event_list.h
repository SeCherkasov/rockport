#pragma once

#include "game/containers/linked_list.h"

namespace nfs::audio {

struct __attribute__((may_alias)) SpeechEventList {
    volatile unsigned dispatch;
    containers::NodeList events;
};
static_assert(sizeof(SpeechEventList) == 0x10);
static_assert(offsetof(SpeechEventList, events) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SpeechEventList speechEventList __asm__("speechEventList");
extern unsigned speechManagerPhase __asm__("speechManagerPhase");
#endif

[[gnu::always_inline]] inline SpeechEventList& SharedSpeechEvents() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return speechEventList;
#else
    return *reinterpret_cast<SpeechEventList*>(0x009933e0u);
#endif
}

[[gnu::always_inline]] inline unsigned& SpeechManagerPhase() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return speechManagerPhase;
#else
    return *reinterpret_cast<unsigned*>(0x00992234u);
#endif
}

}  // namespace nfs::audio
