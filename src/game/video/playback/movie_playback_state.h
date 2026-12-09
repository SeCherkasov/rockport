#pragma once

#include <cstddef>

namespace nfs::video {

struct MoviePlayer;

struct MoviePlaybackState {
    MoviePlayer* player;
    unsigned char unk_04;
    unsigned char formatElapsedTime;
    unsigned char unk_06[2];
};
static_assert(offsetof(MoviePlaybackState, formatElapsedTime) == 5);
static_assert(sizeof(MoviePlaybackState) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MoviePlaybackState moviePlaybackState __asm__("moviePlaybackState");
#endif

[[gnu::always_inline]] inline MoviePlaybackState& MoviePlayback() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return moviePlaybackState;
#else
    return *reinterpret_cast<MoviePlaybackState*>(0x0091cb10u);
#endif
}

}  // namespace nfs::video
