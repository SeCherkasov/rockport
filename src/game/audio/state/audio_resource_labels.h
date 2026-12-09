#pragma once

#include "core/original_data/copy.h"

namespace nfs::audio {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const char turboSoundLabel[12] __asm__("turboSoundLabel");
extern const char frontBarrierImpactEvent[24] __asm__("frontBarrierImpactEvent");
extern const char pursuitBreakerFilterLabel[44] __asm__("pursuitBreakerFilterLabel");
extern const char gameSpeechModuleLabel[16] __asm__("gameSpeechModuleLabel");
extern const NfsCodePtr voiceWorkspaceDispatch[1] __asm__("voiceWorkspaceDispatch");
#endif

inline const char* TurboSoundLabel() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return turboSoundLabel;
#else
    return reinterpret_cast<const char*>(0x00898764u);
#endif
}

inline const char* FrontBarrierImpactEvent() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return frontBarrierImpactEvent;
#else
    return reinterpret_cast<const char*>(0x008987b0u);
#endif
}

inline const char* GameSpeechModuleLabel() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return gameSpeechModuleLabel;
#else
    return reinterpret_cast<const char*>(0x008b2690u);
#endif
}

inline unsigned VoiceWorkspaceDispatchAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(voiceWorkspaceDispatch);
#else
    return 0x00898dd0u;
#endif
}

}  // namespace nfs::audio
