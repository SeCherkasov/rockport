#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::audio {

// Independent publications shared by the NIS stream and speech playback.
// Keep the handshake accesses as BYTEs and the current cue key as a DWORD.
struct NisAudioCueState {
    volatile std::uint8_t playbackReady;
    volatile std::uint8_t secondaryQueryRequested;
    volatile std::uint8_t secondaryQueryReady;
    volatile std::uint8_t initialSelector;
    volatile std::uint32_t currentCueKey;
};
static_assert(offsetof(NisAudioCueState, playbackReady) == 0);
static_assert(offsetof(NisAudioCueState, secondaryQueryRequested) == 1);
static_assert(offsetof(NisAudioCueState, secondaryQueryReady) == 2);
static_assert(offsetof(NisAudioCueState, initialSelector) == 3);
static_assert(offsetof(NisAudioCueState, currentCueKey) == 4);
static_assert(sizeof(NisAudioCueState) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern NisAudioCueState nisAudioCueState;
}
#endif

inline NisAudioCueState& NisAudioCues() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::nisAudioCueState;
#else
    return *reinterpret_cast<NisAudioCueState*>(0x00914340u);
#endif
}

}  // namespace nfs::audio
