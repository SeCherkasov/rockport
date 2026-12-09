#pragma once

#include <cstddef>

namespace nfs::audio {

using CodecCopyCallback = void* (*)(void*, const void*, unsigned);

struct SoundProfileTables {
    char authorPrefix[0x3a];
    signed char channelRoutes[7][6];
    int defaultEnvelope[3];
    CodecCopyCallback copyCallback;
    unsigned char copyReserved[4];
    unsigned short volumeSteps[132];
};

static_assert(offsetof(SoundProfileTables, channelRoutes) == 0x3a);
static_assert(offsetof(SoundProfileTables, defaultEnvelope) == 0x64);
static_assert(offsetof(SoundProfileTables, copyCallback) == 0x70);
static_assert(offsetof(SoundProfileTables, copyReserved) == 0x74);
static_assert(offsetof(SoundProfileTables, volumeSteps) == 0x78);
static_assert(sizeof(SoundProfileTables) == 0x180);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SoundProfileTables soundProfileTables;
#endif

inline SoundProfileTables& SoundProfileState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return soundProfileTables;
#else
    return *reinterpret_cast<SoundProfileTables*>(0x0090C690u);
#endif
}

}  // namespace nfs::audio
