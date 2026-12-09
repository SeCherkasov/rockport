#pragma once

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#endif

namespace nfs::audio {

// The NIS stream is slot 0; the pursuit speech controller is slot 1.
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
inline void* ReadSpeechModuleSlot(int index) {
    return *reinterpret_cast<void* const*>(NFS_AT(bss_0099222C) +
                                           static_cast<unsigned>(index) * 4u);
}
#else
void* ReadSpeechModuleSlot(int index);
#endif

}  // namespace nfs::audio
