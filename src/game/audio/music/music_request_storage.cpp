#include "game/audio/music/music_request_storage.h"

namespace nfs::audio {
constinit MusicRequestStorage gMusicRequests = {
    {},
    {
        {0x00000000u, 0xffffffffu, 0x00000000u, 0xffffffffu, 0xffffffffu, 0xffffffffu},
        {0x00000000u, 0xffffffffu, 0x00000000u, 0xffffffffu, 0xffffffffu, 0xffffffffu},
    },
};
}  // namespace nfs::audio
